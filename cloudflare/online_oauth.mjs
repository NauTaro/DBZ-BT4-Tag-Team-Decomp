import {createSession, sha256} from './online_auth.mjs';

export const OAUTH_PATH = '/v5/auth/oauth';
const TTL = 5 * 60 * 1000;
const tokenPattern = /^[a-f0-9]{64}$/;
const loopbackReturn = 'http://127.0.0.1:43820/online-auth/return';

const providers = {
    discord: {
        authorize: 'https://discord.com/oauth2/authorize',
        token: 'https://discord.com/api/v10/oauth2/token',
        info: 'https://discord.com/api/v10/users/@me',
        issuer: 'https://discord.com',
        scope: 'identify',
        subject: data => typeof data?.id === 'string' && /^[0-9]{16,22}$/.test(data.id) ? data.id : null,
    },
    google: {
        authorize: 'https://accounts.google.com/o/oauth2/v2/auth',
        token: 'https://oauth2.googleapis.com/token',
        info: 'https://openidconnect.googleapis.com/v1/userinfo',
        issuer: 'https://accounts.google.com',
        scope: 'openid',
        subject: data => typeof data?.sub === 'string' && /^[0-9]{1,64}$/.test(data.sub) ? data.sub : null,
    },
};

export const OAUTH_SCHEMA = `
CREATE TABLE IF NOT EXISTS online_oauth_flows(
    state_hash TEXT PRIMARY KEY,
    proof_hash TEXT NOT NULL UNIQUE,
    provider TEXT NOT NULL,
    verifier TEXT NOT NULL,
    action TEXT NOT NULL,
    link_user TEXT,
    expires INTEGER NOT NULL,
    status TEXT NOT NULL,
    subject TEXT,
    ticket_hash TEXT
);
CREATE INDEX IF NOT EXISTS online_oauth_expires ON online_oauth_flows(expires);
`;

function randomToken() {
    return [...crypto.getRandomValues(new Uint8Array(32))]
        .map(byte => byte.toString(16).padStart(2, '0')).join('');
}

async function challenge(verifier) {
    const bytes = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(verifier));
    return btoa(String.fromCharCode(...new Uint8Array(bytes)))
        .replace(/=/g, '').replace(/\+/g, '-').replace(/\//g, '_');
}

function config(env, provider) {
    if (!Object.hasOwn(providers, provider)) throw new Error('BAD_REQUEST');
    const client = env[`OAUTH_${provider.toUpperCase()}_CLIENT_ID`];
    const secret = env[`OAUTH_${provider.toUpperCase()}_CLIENT_SECRET`];
    let origin;
    try { origin = new URL(env.OAUTH_PUBLIC_ORIGIN); } catch {}
    if (!client || !secret || !origin || origin.protocol !== 'https:' || origin.username || origin.password ||
        origin.pathname !== '/' || origin.search || origin.hash) {
        throw new Error('OAUTH_NOT_CONFIGURED');
    }
    return {...providers[provider], client, secret, callback: origin.origin + OAUTH_PATH + '/callback/' + provider};
}

function browserError(status = 400) {
    return new Response('BT4 Online. Authorization did not complete. Return to the game to try again.', {
        status,
        headers: {'Content-Type': 'text/plain; charset=utf-8', 'Cache-Control': 'no-store', 'Referrer-Policy': 'no-referrer'},
    });
}

export async function startOAuth(core, env, body, user) {
    const {provider, action} = body ?? {};
    if (!['link', 'sign_in', 'recover'].includes(action)) throw new Error('BAD_REQUEST');
    if (action === 'link' && !user) throw new Error('AUTH_REQUIRED');
    const cfg = config(env, provider);
    const state = randomToken(), proof = randomToken(), verifier = randomToken();
    const expires = core.now() + TTL;
    const url = new URL(cfg.authorize);
    url.search = new URLSearchParams({
        client_id: cfg.client, redirect_uri: cfg.callback, response_type: 'code', scope: cfg.scope,
        state, code_challenge: await challenge(verifier), code_challenge_method: 'S256',
        prompt: provider === 'google' ? 'select_account' : 'consent',
    });
    core.run('DELETE FROM online_oauth_flows WHERE expires<=?', core.now());
    core.run(`INSERT INTO online_oauth_flows(state_hash,proof_hash,provider,verifier,action,link_user,expires,status)
              VALUES(?,?,?,?,?,?,?,'waiting')`, await sha256(state), await sha256(proof), provider, verifier,
              action, action === 'link' ? user : null, expires);
    return {authorization_url: url.toString(), proof, expires_in: TTL / 1000};
}

export async function finishOAuthBrowser(core, env, provider, url, fetcher = fetch) {
    const cfg = config(env, provider);
    const state = url.searchParams.get('state') ?? '';
    const code = url.searchParams.get('code');
    const issuer = url.searchParams.get('iss');
    if (!tokenPattern.test(state) || url.origin + url.pathname !== cfg.callback ||
        (provider === 'discord' && issuer !== cfg.issuer) || (issuer !== null && issuer !== cfg.issuer)) {
        return browserError();
    }
    const hash = await sha256(state);
    const flow = core.one(`UPDATE online_oauth_flows SET status='exchanging'
        WHERE state_hash=? AND provider=? AND expires>? AND status='waiting' RETURNING verifier`,
        hash, provider, core.now());
    if (!flow) return browserError();
    try {
        if (!code || code.length > 4096 || url.searchParams.has('error')) throw new Error('OAUTH_CANCELLED');
        const response = await fetcher(cfg.token, {
            method: 'POST',
            body: new URLSearchParams({
                grant_type: 'authorization_code', client_id: cfg.client, client_secret: cfg.secret,
                code_verifier: flow.verifier, redirect_uri: cfg.callback, code,
            }),
            redirect: 'error', signal: AbortSignal.timeout(8000),
        });
        if (!response.ok) throw new Error('OAUTH_PROVIDER_ERROR');
        const {access_token} = await response.json();
        if (typeof access_token !== 'string' || !access_token || access_token.length > 8192) {
            throw new Error('OAUTH_PROVIDER_ERROR');
        }
        const identity = await fetcher(cfg.info, {
            headers: {Authorization: 'Bearer ' + access_token}, redirect: 'error', signal: AbortSignal.timeout(8000),
        });
        if (!identity.ok) throw new Error('OAUTH_PROVIDER_ERROR');
        const subject = cfg.subject(await identity.json());
        if (!subject) throw new Error('OAUTH_PROVIDER_ERROR');
        const ticket = randomToken();
        core.run(`UPDATE online_oauth_flows SET status='ready',subject=?,ticket_hash=?,verifier='' WHERE state_hash=?`,
            subject, await sha256(ticket), hash);
        return new Response(null, {status: 303, headers: {
            Location: loopbackReturn + '?ticket=' + ticket,
            'Cache-Control': 'no-store', 'Referrer-Policy': 'no-referrer',
        }});
    } catch {
        core.run(`UPDATE online_oauth_flows SET status='failed',verifier='' WHERE state_hash=?`, hash);
        return browserError();
    }
}

export async function redeemOAuth(core, storage, env, body, currentUser) {
    if (typeof body?.proof !== 'string' || typeof body.ticket !== 'string' ||
        !tokenPattern.test(body.proof) || !tokenPattern.test(body.ticket)) throw new Error('AUTH_REQUIRED');
    const [proof, ticket] = await Promise.all([sha256(body.proof), sha256(body.ticket)]);
    const user = storage.transactionSync(() => {
        const flow = core.one(`SELECT provider,action,link_user,subject FROM online_oauth_flows
            WHERE proof_hash=? AND ticket_hash=? AND expires>? AND status='ready'`, proof, ticket, core.now());
        if (!flow || (flow.action === 'link' && currentUser !== flow.link_user)) throw new Error('AUTH_REQUIRED');
        const source = 'oauth:' + flow.provider;
        const existing = core.one('SELECT user_id FROM online_aliases WHERE source=? AND subject=?', source, flow.subject)?.user_id;
        let target = existing;
        if (flow.action === 'link') {
            if (existing && existing !== flow.link_user) throw new Error('OAUTH_ALREADY_LINKED');
            const linked = core.one('SELECT subject FROM online_aliases WHERE source=? AND user_id=?', source, flow.link_user)?.subject;
            if (linked && linked !== flow.subject) throw new Error('OAUTH_ALREADY_LINKED');
            target = flow.link_user;
        } else if (!target && flow.action === 'recover') {
            throw new Error('OAUTH_ACCOUNT_NOT_FOUND');
        } else if (!target) {
            if (core.one("SELECT value FROM online_meta WHERE key='admission'")?.value !== 'open') {
                throw new Error('MIGRATION_IN_PROGRESS');
            }
            target = crypto.randomUUID();
            core.run('INSERT INTO online_users VALUES(?,?)', target, core.now());
        }
        if (!existing) core.run('INSERT INTO online_aliases VALUES(?,?,?)', source, flow.subject, target);
        core.run('DELETE FROM online_oauth_flows WHERE proof_hash=?', proof);
        return target;
    });
    return createSession(core, user, env.AUTH_SECRET);
}
