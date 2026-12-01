import assert from 'node:assert/strict';
import test from 'node:test';
import {DatabaseSync} from 'node:sqlite';
import {OnlineCore} from '../online_core.mjs';
import {verifyAccess} from '../online_auth.mjs';
import {finishOAuthBrowser, redeemOAuth, startOAuth} from '../online_oauth.mjs';
import {OnlineCoordinator} from '../online_worker.mjs';

const env = {
    AUTH_SECRET: 'test-key-'.repeat(8),
    OAUTH_PUBLIC_ORIGIN: 'https://bt4.example',
    OAUTH_DISCORD_CLIENT_ID: '123456789012345678',
    OAUTH_DISCORD_CLIENT_SECRET: 'discord-worker-test',
    OAUTH_GOOGLE_CLIENT_ID: 'google-worker-test',
    OAUTH_GOOGLE_CLIENT_SECRET: 'google-worker-test',
};

function fixture() {
    const db = new DatabaseSync(':memory:');
    let now = Date.now();
    const core = new OnlineCore({
        exec(query, ...args) {
            if (!args.length && !/^(SELECT|PRAGMA table_info)/i.test(query)) {
                db.exec(query);
                return [];
            }
            return db.prepare(query).all(...args);
        },
    }, () => now);
    const storage = {
        transactionSync(fn) {
            db.exec('BEGIN');
            try {
                const data = fn();
                db.exec('COMMIT');
                return data;
            } catch (err) {
                db.exec('ROLLBACK');
                throw err;
            }
        },
    };
    core.run("INSERT INTO online_meta VALUES('admission','open') ON CONFLICT(key) DO UPDATE SET value='open'");
    function user(name) {
        const id = crypto.randomUUID();
        core.run('INSERT INTO online_users VALUES(?,?)', id, now);
        core.command(id, 'nickname_set', {name});
        return id;
    }
    return {core, storage, user, advance: ms => { now += ms; }};
}

function callback(proof, provider) {
    const auth = new URL(proof.authorization_url);
    const url = new URL(auth.searchParams.get('redirect_uri'));
    url.searchParams.set('state', auth.searchParams.get('state'));
    url.searchParams.set('code', 'from-provider');
    if (provider === 'discord') url.searchParams.set('iss', 'https://discord.com');
    assert.equal(auth.searchParams.get('code_challenge_method'), 'S256');
    assert.notEqual(auth.searchParams.get('state'), proof.proof);
    return url;
}

function providerResponse(provider, subject) {
    return async (url, opts) => {
        if (url.endsWith('/token')) {
            assert.equal(opts.method, 'POST');
            assert.match(opts.body.get('code_verifier'), /^[a-f0-9]{64}$/);
            assert.match(opts.body.get('redirect_uri'), new RegExp('/callback/' + provider + '$'));
            return Response.json({access_token: 'provider-access-token'});
        }
        assert.equal(opts.headers.Authorization, 'Bearer provider-access-token');
        return Response.json(provider === 'discord' ? {id: subject} : {sub: subject});
    };
}

async function authorize(f, provider, action, user, subject = '123456789012345678') {
    const flow = await startOAuth(f.core, env, {provider, action}, user);
    const browser = callback(flow, provider);
    const response = await finishOAuthBrowser(f.core, env, provider, browser, providerResponse(provider, subject));
    assert.equal(response.status, 303);
    const next = new URL(response.headers.get('Location'));
    assert.equal(next.origin, 'http://127.0.0.1:43820');
    assert.equal(next.pathname, '/online-auth/return');
    assert.equal(next.searchParams.size, 1);
    return {proof: flow.proof, ticket: next.searchParams.get('ticket')};
}

test('Discord links existing progress and recovers that same account without the old device', async () => {
    const f = fixture();
    const previous = f.user('Veteran');
    const other = f.user('Other');
    const link = await authorize(f, 'discord', 'link', previous);
    await assert.rejects(redeemOAuth(f.core, f.storage, env, link, other), /AUTH_REQUIRED/);
    const session = await redeemOAuth(f.core, f.storage, env, link, previous);
    assert.equal(await verifyAccess(session.access_token, env.AUTH_SECRET, f.core.now()), previous);
    await assert.rejects(redeemOAuth(f.core, f.storage, env, link, previous), /AUTH_REQUIRED/);
    const recovery = await authorize(f, 'discord', 'recover', null);
    const restored = await redeemOAuth(f.core, f.storage, env, recovery, null);
    assert.equal(restored.user.id, previous);
    assert.equal(f.core.name(previous), 'Veteran');
    const takeover = await authorize(f, 'discord', 'link', other);
    await assert.rejects(redeemOAuth(f.core, f.storage, env, takeover, other), /OAUTH_ALREADY_LINKED/);
});

test('Google sign-in creates a stable account and recovery refuses an unlinked identity', async () => {
    const f = fixture();
    const first = await authorize(f, 'google', 'sign_in', null);
    const account = await redeemOAuth(f.core, f.storage, env, first, null);
    const again = await authorize(f, 'google', 'sign_in', null);
    assert.equal((await redeemOAuth(f.core, f.storage, env, again, null)).user.id, account.user.id);
    const unknown = await authorize(f, 'google', 'recover', null, '000111222333');
    await assert.rejects(redeemOAuth(f.core, f.storage, env, unknown, null), /OAUTH_ACCOUNT_NOT_FOUND/);
    assert.equal(f.core.one('SELECT COUNT(*) AS n FROM online_users').n, 1);
});

test('wrong issuer, expired state and mismatched browser ticket cannot redeem a session', async () => {
    const f = fixture();
    const waiting = await startOAuth(f.core, env, {provider: 'discord', action: 'sign_in'}, null);
    const url = callback(waiting, 'discord');
    url.searchParams.set('iss', 'https://example.com');
    const never = async () => assert.fail('Provider accessed for invalid callback');
    assert.equal((await finishOAuthBrowser(f.core, env, 'discord', url, never)).status, 400);
    f.advance(301000);
    assert.equal((await finishOAuthBrowser(f.core, env, 'discord', callback(waiting, 'discord'), never)).status, 400);
    const one = await authorize(f, 'discord', 'sign_in', null);
    const two = await authorize(f, 'google', 'sign_in', null);
    await assert.rejects(redeemOAuth(f.core, f.storage, env, {...one, ticket: two.ticket}, null), /AUTH_REQUIRED/);
    await assert.rejects(startOAuth(f.core, {}, {provider: 'google', action: 'sign_in'}, null), /OAUTH_NOT_CONFIGURED/);
});

test('the Worker keeps Google and existing guest sessions usable while Discord is unconfigured', async () => {
    const {core, storage} = fixture();
    const worker = Object.assign(Object.create(OnlineCoordinator.prototype), {
        core, ctx: {storage}, authTail: Promise.resolve(),
        env: {
            AUTH_SECRET: env.AUTH_SECRET,
            OAUTH_PUBLIC_ORIGIN: env.OAUTH_PUBLIC_ORIGIN,
            OAUTH_GOOGLE_CLIENT_ID: env.OAUTH_GOOGLE_CLIENT_ID,
            OAUTH_GOOGLE_CLIENT_SECRET: env.OAUTH_GOOGLE_CLIENT_SECRET,
        },
    });
    const call = (path, body) => worker.fetch(new Request(env.OAUTH_PUBLIC_ORIGIN + path, {
        method: 'POST', body: JSON.stringify(body),
    }));
    const guest = await (await call('/v5/auth/start', {})).json();
    assert.ok(guest.user.id);
    const discord = await call('/v5/auth/oauth/start', {provider: 'discord', action: 'recover'});
    assert.equal((await discord.json()).error, 'OAUTH_NOT_CONFIGURED');
    const google = await call('/v5/auth/oauth/start', {provider: 'google', action: 'recover'});
    assert.equal(google.status, 200);
    assert.equal(new URL((await google.json()).authorization_url).hostname, 'accounts.google.com');
    const refreshed = await (await call('/v5/auth/refresh', {refresh_token: guest.refresh_token})).json();
    assert.equal(refreshed.user.id, guest.user.id);
});
