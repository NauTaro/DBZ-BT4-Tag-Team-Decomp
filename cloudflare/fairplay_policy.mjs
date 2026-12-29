import {reviewQueue} from './fairplay.mjs';
import {diosTubeWindow} from './dios_tube.mjs';
export const reason='Sistema de combate automatizado detectado en tu instalación';
export const policySchema=`
CREATE TABLE IF NOT EXISTS fairplay_hits_v1(
 match_id TEXT NOT NULL, user_id TEXT NOT NULL, rule TEXT NOT NULL,
 PRIMARY KEY(match_id,user_id),
 FOREIGN KEY(match_id,user_id) REFERENCES dios_tube_records(match_id,user_id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS fairplay_user_v1 ON fairplay_hits_v1(user_id,match_id);
CREATE TABLE IF NOT EXISTS fairplay_audit_v1(
 match_id TEXT NOT NULL, user_id TEXT NOT NULL, authorized_by TEXT NOT NULL,
 applied INTEGER NOT NULL, expires INTEGER, PRIMARY KEY(match_id,user_id)
);`;

// Only the full administrator can enable a vetted rule. No account secret in the game.
export function configure(core,env,body){
    if(body?.enabled===false){
        core.run("DELETE FROM online_meta WHERE key='fairplay_rule'");
        return {enabled:false};
    }
    const owner=env.FAIRPLAY_OWNER_ID,hash=env.FAIRPLAY_MODULE_SHA256;
    if(body?.enabled!==true||typeof owner!=='string'||typeof hash!=='string'||
       !/^[a-f0-9]{64}$/.test(hash)||/^0+$/.test(hash)||
       !core.one('SELECT 1 FROM online_users WHERE id=?',owner))throw Error('BAD_REQUEST');
    core.run("INSERT OR REPLACE INTO online_meta VALUES('fairplay_rule',?)",JSON.stringify({owner,hash,start:core.now()}));
    return {enabled:true};
}
export function enforce(core,env,user,args,state){
    if(state!=='waiting'&&state!=='ready')return;
    const value=core.one("SELECT value FROM online_meta WHERE key='fairplay_rule'")?.value;
    if(!value)return;
    let rule;
    try { rule=JSON.parse(value); } catch { return; }
    if(!rule||!Number.isSafeInteger(rule.start)||rule.start<0||
       typeof rule.owner!=='string'||!rule.owner||typeof rule.hash!=='string'||
       !/^[a-f0-9]{64}$/.test(rule.hash)||/^0+$/.test(rule.hash))return;
    const {owner,hash,start}=rule;
    if(owner!==env.FAIRPLAY_OWNER_ID||hash!==env.FAIRPLAY_MODULE_SHA256)return;
    const now=core.now(),id=args.id;
    const m=core.one('SELECT a,b,completed,admitted FROM ranked_matches WHERE id=?',id);
    if(!m||m.completed>now||m.admitted>m.completed||m.admitted<=start||m.a===m.b||m.completed<now-180000||![m.a,m.b].includes(user))return;
    // Bind a positive observation to the authenticated sender, never a supplied target.
    if(args.moduleMatch===hash && args.build==='0.1.40.0-R5.4')
        core.run('INSERT OR IGNORE INTO fairplay_hits_v1 VALUES(?,?,?)',id,user,value);
    if(state!=='ready')return;
    // Corroboration may arrive after the observation. Require both matches
    // to have matching records and the same subject and finding family.
    const hits=core.rows(`SELECT DISTINCT h.user_id, old.family
        FROM fairplay_hits_v1 h
        JOIN ranked_matches r ON r.id=h.match_id
        JOIN fairplay_review_v1 old ON old.match_id=r.id
        JOIN fairplay_review_v1 cur ON cur.match_id=? AND cur.family=old.family
        WHERE h.rule=? AND h.user_id IN (?,?)
          AND h.user_id=CASE old.seat WHEN 0 THEN r.a ELSE r.b END
          AND h.user_id=CASE cur.seat WHEN 0 THEN ? ELSE ? END
          AND r.admitted>? AND r.completed BETWEEN ? AND ?
          AND r.void=0 AND r.a<>r.b AND r.winner IN(r.a,r.b)
          AND NOT EXISTS(SELECT 1 FROM ranked_abandonments x WHERE x.match_id=r.id AND x.confirmed IS NOT NULL)
          AND NOT EXISTS(SELECT 1 FROM fairplay_audit_v1 a WHERE a.user_id=h.user_id
              AND (a.applied>=r.admitted OR a.applied>=?))`,
          id,value,m.a,m.b,m.a,m.b,start,now-180000,now,m.admitted);
    if(!hits.length)return;
    const window=diosTubeWindow(now);

    for(const {user_id:subject,family} of hits){
        if(core.banReason(subject)!==null)continue;
        // A reversal must consume the corroborating matches too, not just the hit.
        const last=core.one('SELECT MAX(applied) AS cutoff FROM fairplay_audit_v1 WHERE user_id=?',subject);
        const after=Math.max(start,last?.cutoff??0);
        const queue=reviewQueue(core,Math.max(after,window.since),now,{subject,after});
        if(!queue.some(q=>q.subject===subject && q.family===family))continue;
        const expires=null;
        core.setBan({user:subject,reason,expires});
        core.run('INSERT INTO fairplay_audit_v1 VALUES(?,?,?,?,?)',id,subject,owner,now,expires);
    }
}
