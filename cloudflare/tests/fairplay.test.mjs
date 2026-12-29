import test from 'node:test';
import assert from 'node:assert/strict';
import {DatabaseSync} from 'node:sqlite';
import {OnlineCore} from '../online_core.mjs';
import {analyze,reviewQueue} from '../fairplay.mjs';
import {pruneDiosTubePreviews,diosTubeWindow} from '../dios_tube.mjs';
function fixture(){
    const db=new DatabaseSync(':memory:');let now=Date.parse('2026-11-11T15:00:00Z');
    const sql={exec(q,...args){if(!args.length&&!/^(SELECT|PRAGMA table_info)/i.test(q)){db.exec(q);return [];}return db.prepare(q).all(...args);}};
    const c=new OnlineCore(sql,()=>now);const ids=[];
    function user(name){const id=crypto.randomUUID();c.run('INSERT INTO online_users VALUES(?,?)',id,now);if(name)c.command(id,'nickname_set',{name});ids.push(id);return id;}
    const invoke=(u,op,a={})=>{db.exec('BEGIN');try{const r=c.command(u,op,a);db.exec('COMMIT');return r;}catch(e){db.exec('ROLLBACK');throw e;}};
    return {c,db,user,invoke,tick:n=>now+=n,ids};
}
function record(id,seat=0,mode='fixed',frames=1200){
    const data=Buffer.alloc(12*frames);
    const set=(s,t,v)=>data[(s*6+2)*frames+4*t]=v;
    for(let i=0,t=22;t<frames-12;i++,t+=mode==='periodic'?30:24+i%17){
        set(1-seat,t,i%2?4:8);
        if(mode==='held'||mode==='burst')continue;
        set(seat,t+(mode==='varied'?i%11:2),mode==='clash'?12:mode==='directional'?24:1);
    }
    if(mode==='held'||mode==='burst')for(let t=0;t<frames;t+=mode==='held'?1:3)set(seat,t,1);
    return {id,build:'0.1.40.0-R5.4',stage:4,fighters:[[86,0],[31,1]],frames,tracks:[frames,frames],
        time:4,random:Buffer.alloc(2508).toString('base64'),inputs:data.toString('base64'),
        stats:{hits:32,zCounters:5,longestCombo:9}};
}
function match(f,id,a,b){
    const t=f.c.now();
    f.c.run('INSERT INTO ranked_matches(id,season,a,b,admitted,seen_a,seen_b,completed,winner) VALUES(?,?,?,?,?,?,?,?,?)',
        id,'test',a,b,t-10000,t,t,t,a);
}
test('R5.4 seat and family / bounded parsing',()=>{
    for(const seat of [0,1])for(const mode of ['fixed','directional']){
        const result=analyze(record('m',seat,mode,9000));
        assert.equal(result.length,1);
        assert.equal(result[0].seat,seat);
        assert.equal(result[0].family,mode==='fixed'?'guard':mode);
    }
    for(const mode of ['periodic','held','burst','clash','varied'])assert.deepEqual(analyze(record('m',0,mode)),[]);
    for(const patch of [{tracks:[1199,1200]},{frames:9001},{inputs:'bad'},{build:'0.1.39.6-R3.4'}])
        assert.deepEqual(analyze({...record('m'),...patch}),[]);
});
test('two parties, no duplicate, no public signal, different opponents, invalidation and expiry',()=>{
    const f=fixture(),a=f.user('AlphaOne'),b=f.user('BravoTwo'),c=f.user('Charlie3');
    const queue=()=>{const w=diosTubeWindow(f.c.now());return reviewQueue(f.c,w.since,w.until)};
    const submit=(u,r)=>f.invoke(u,'dios_tube_submit',r).state;
    match(f,'x',a,b);
    assert.throws(()=>submit(c,record('x')),/REPLAY_UNAVAILABLE/);
    assert.throws(()=>submit(a,{...record('x'),build:'0.1.40.0-R6.0'}),/BAD_REPLAY_RECORD/);
    assert.equal(submit(a,record('x')),'waiting');
    assert.equal(submit(a,record('x')),'waiting');
    assert.equal(submit(b,record('x',0,'held')),'mismatch');
    assert.equal(f.c.rows('SELECT * FROM fairplay_review_v1').length,0);
    for(let i=0;i<4;i++){
        const id='r'+i,opp=i===3?c:b;
        match(f,id,i%2?opp:a,i%2?a:opp);
        const r=record(id,i%2);
        assert.equal(submit(a,r),'waiting');
        assert.equal(submit(opp,{...r,ping:31}),'ready');
        assert.equal(submit(a,r),'ready');
        assert.equal(queue().length,i===3?1:0);
    }
    assert.equal(queue()[0].subject,a);
    assert.equal(queue()[0].matches,4);
    assert.equal(f.c.rows('SELECT * FROM fairplay_review_v1').length,4);
    const list=f.invoke(a,'dios_tube_list',{build:record('x').build}).replays;
    assert.equal(list.length,4);
    assert.doesNotMatch(JSON.stringify(list),/fairplay|aligned|samples|subject/);
    f.c.run("UPDATE ranked_matches SET void=1 WHERE id='r3'");
    assert.equal(queue().length,0);
    f.tick(86400001);
    pruneDiosTubePreviews(f.c,f.c.now());
    assert.equal(f.c.rows('SELECT * FROM fairplay_review_v1').length,0);
});
test('review failure does not block replay',()=>{
    const f=fixture(),a=f.user(),b=f.user();
    match(f,'x',a,b);
    f.db.exec('DROP TABLE fairplay_review_v1');
    for(const u of [a,b])assert.equal(f.invoke(u,'dios_tube_submit',record('x')).state,u===a?'waiting':'ready');
});
import {spawnSync} from 'node:child_process';
import {mkdtempSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {fileURLToPath} from 'node:url';
test('offline operator reads a private snapshot without exposing account ids',()=>{
    const tmp=mkdtempSync(tmpdir()+'/ac01-');
    try{
        const f=fixture(),a=f.user(),b=f.user(),c=f.user();
        f.tick(Date.now()-f.c.now());
        for(let i=0;i<3;i++){
            const id='sample'+i,opp=i===1?b:c;
            match(f,id,a,opp);
            for(const u of [a,opp])f.invoke(u,'dios_tube_submit',record(id));
        }
        f.db.prepare('VACUUM INTO ?').run(tmp+'/sample.db');
        const cli=fileURLToPath(new URL('../tools/fairplay_review.mjs',import.meta.url));
        const r=spawnSync(process.execPath,[cli,tmp+'/sample.db'],{encoding:'utf8'});
        assert.equal(r.status,0,r.stderr);
        for(const u of [a,b,c])assert.equal(r.stdout.includes(u),false);
        assert.equal(JSON.parse(r.stdout).results[0].cases.length,3);
    }finally{rmSync(tmp,{recursive:true});}
});
import {OnlineCoordinator} from '../online_worker.mjs';
import {policySchema,reason} from '../fairplay_policy.mjs';
function adminFixture(){
    const f=fixture(),owner=f.user(),a=f.user(),b=f.user(),c=f.user();
    f.db.exec(policySchema);
    const env={ADMIN_SECRET:crypto.randomUUID(),RELEASE_ADMIN_SECRET:crypto.randomUUID(),
        FAIRPLAY_MODULE_SHA256:'de'.repeat(32),FAIRPLAY_OWNER_ID:owner};
    const worker=Object.assign(Object.create(OnlineCoordinator.prototype),{env,core:f.c,
        ctx:{storage:{transactionSync:fn=>{f.db.exec('BEGIN');try{const out=fn();f.db.exec('COMMIT');return out;}
            catch(e){f.db.exec('ROLLBACK');throw e;}}},getWebSockets:()=>[]}});
    const admin=(enabled,secret=env.ADMIN_SECRET)=>worker.fetch(new Request('https://example.com/v5/admin/fairplay',
        {method:'POST',headers:{Authorization:'Bearer '+secret},body:JSON.stringify({enabled})}));
    return {...f,owner,a,b,other:c,env,worker,admin};
}
test('admin only, verified rule plus corroboration, session binding, ban and undo',async()=>{
    const f=adminFixture(),{a,b,other,owner,env,worker}=f;
    assert.equal((await f.admin(true,env.RELEASE_ADMIN_SECRET)).status,401);
    assert.equal((await f.admin(true,'wrong')).status,401);
    assert.equal((await f.admin(true)).status,200);
    f.tick(12000);
    for(let i=0;i<4;i++){
        const id='case'+i,opp=i===1?other:b;
        match(f,id,a,opp);
        const r=record(id);
        await worker.execute(a,'dios_tube_submit',{...r,user:opp,moduleMatch:i===3?env.FAIRPLAY_MODULE_SHA256:'invalid'});
        assert.equal(f.c.banReason(a),null);
        await worker.execute(opp,'dios_tube_submit',{...r,user:a,moduleMatch:env.FAIRPLAY_MODULE_SHA256});
        assert.equal(f.c.banReason(opp),null);
        assert.equal(f.c.banReason(a),i===3?reason:null);
    }
    assert.deepEqual(await worker.execute(a,'nickname_get',{}),{state:'banned',reason});
    const audit=f.c.rows('SELECT * FROM fairplay_audit_v1');
    assert.equal(audit.length,1);
    assert.equal(audit[0].authorized_by,owner);
    assert.equal(audit[0].expires,null);
    assert.equal(f.c.one("SELECT expires FROM online_sanctions WHERE user_id=?",a).expires,null);
    const tenYears=3653*86400000;
    f.tick(tenYears);
    assert.equal(f.c.banReason(a),reason);
    f.tick(-tenYears);
    const undo=await worker.fetch(new Request('https://example.com/v5/admin/online-ban',{
        method:'POST',headers:{Authorization:'Bearer '+env.ADMIN_SECRET},
        body:JSON.stringify({state:'unbanned',user:a})}));
    assert.equal(undo.status,200);
    await worker.execute(b,'dios_tube_submit',record('case3'));
    assert.equal(f.c.banReason(a),null);
    assert.equal((await f.admin(false)).status,200);
});
test('off by default, missing rule, wrong rule and removed policy never punish',async()=>{
    const f=adminFixture(),{a,b,other,env,worker}=f;
    const hash=env.FAIRPLAY_MODULE_SHA256;
    delete env.FAIRPLAY_MODULE_SHA256;
    assert.notEqual((await f.admin(true)).status,200);
    env.FAIRPLAY_MODULE_SHA256=hash;
    for(let i=0;i<7;i++){
        if(i===3)await f.admin(true);
        if(i===6)await f.admin(false);
        f.tick(12000);
        const id='safe'+i,opp=i%2?other:b;
        match(f,id,a,opp);
        const r=record(id);
        await worker.execute(opp,'dios_tube_submit',r);
        await worker.execute(a,'dios_tube_submit',{...r,moduleMatch:i>=3&&i<6?'ab'.repeat(32):hash});
        assert.equal(f.c.banReason(a),null);
    }
});

test('a recent verified hit can precede corroboration, undo consumes evidence',async()=>{
    const f=adminFixture(),{a,b,other,env,worker}=f;
    await f.admin(true);
    for(let i=0;i<4;i++){
        f.tick(15000);
        const id='early'+i,opp=i%2?other:b;
        match(f,id,a,opp);
        const r=record(id);
        await worker.execute(a,'dios_tube_submit',{...r,moduleMatch:i===0?env.FAIRPLAY_MODULE_SHA256:undefined});
        await worker.execute(opp,'dios_tube_submit',r);
        assert.equal(f.c.banReason(opp),null);
        assert.equal(f.c.banReason(a),i===2?reason:null);
        if(i===2){
            const undo=await worker.fetch(new Request('https://example.com/v5/admin/online-ban',{
                method:'POST',headers:{Authorization:'Bearer '+env.ADMIN_SECRET},
                body:JSON.stringify({state:'unbanned',user:a})}));
            assert.equal(undo.status,200);
        }
    }
    assert.equal(f.c.rows('SELECT * FROM fairplay_audit_v1').length,1);
});
for(const mode of ['expired','void','mismatch','unrelated','single-opponent']){
    test('earlier observation cannot punish / '+mode,async()=>{
        const f=adminFixture(),{a,b,other,env,worker}=f;
        await f.admin(true);
        for(let i=0;i<5;i++){
            f.tick(i===1&&mode==='expired'?200000:15000);
            const id='ignore'+i,opp=i%2&&mode!=='single-opponent'?other:b;
            match(f,id,a,opp);
            const r=record(id,0,i===0&&mode==='unrelated'?'held':'fixed');
            await worker.execute(a,'dios_tube_submit',{...r,moduleMatch:i===0?env.FAIRPLAY_MODULE_SHA256:undefined});
            await worker.execute(opp,'dios_tube_submit',i===0&&mode==='mismatch'?{...r,stage:5}:r);
            if(i===0&&mode==='void')f.c.run('UPDATE ranked_matches SET void=1 WHERE id=?',id);
            assert.equal(f.c.banReason(a),null);
            assert.equal(f.c.banReason(opp),null);
        }
    });
}

async function paired(f,id,opp,signal=true) {
    f.tick(15000);
    match(f,id,f.a,opp);
    const r=record(id);
    await f.worker.execute(f.a,'dios_tube_submit',{...r,moduleMatch:signal?f.env.FAIRPLAY_MODULE_SHA256:undefined});
    await f.worker.execute(opp,'dios_tube_submit',r);
}
test('AC04 / a reversed decision requires an entirely fresh set of matches',async()=>{
    const f=adminFixture();
    await f.admin(true);
    for(let i=0;i<3;i++)await paired(f,'first'+i,i===1?f.other:f.b);
    assert.equal(f.c.banReason(f.a),reason);
    const undo=await f.worker.fetch(new Request('https://example.com/v5/admin/online-ban',{
        method:'POST',headers:{Authorization:'Bearer '+f.env.ADMIN_SECRET},
        body:JSON.stringify({state:'unbanned',user:f.a})}));
    assert.equal(undo.status,200);
    await paired(f,'after0',f.b);
    assert.equal(f.c.banReason(f.a),null);
    await paired(f,'after1',f.other,false);
    assert.equal(f.c.banReason(f.a),null);
    await paired(f,'after2',f.b,false);
    assert.equal(f.c.banReason(f.a),reason);
    assert.equal(f.c.rows('SELECT * FROM fairplay_audit_v1').length,2);
});
test('AC04 / a match already underway at activation cannot count as new evidence',async()=>{
    const f=adminFixture();
    await f.admin(true);
    f.tick(-10000);
    await paired(f,'before',f.other,false);
    await paired(f,'later1',f.b);
    await paired(f,'later2',f.b);
    assert.equal(f.c.banReason(f.a),null);
    await paired(f,'later3',f.other,false);
    assert.equal(f.c.banReason(f.a),reason);
});
test('AC04 / only the sanctioned account loses sessions and live sockets',async()=>{
    const f=adminFixture(),closed=[];
    await f.admin(true);
    const ids=[f.a,f.b,f.other];
    f.worker.ctx.getWebSockets=()=>ids.map(user=>({deserializeAttachment:()=>({user}),close:code=>closed.push([user,code])}));
    for(const user of ids)f.c.run('INSERT INTO online_sessions VALUES(?,?,?)',crypto.randomUUID(),user,f.c.now()+3600000);
    for(let i=0;i<3;i++)await paired(f,'connection'+i,i===1?f.other:f.b);
    assert.deepEqual(closed,[[f.a,1008]]);
    assert.deepEqual(f.c.rows('SELECT user_id FROM online_sessions').map(x=>x.user_id).sort(),ids.slice(1).sort());
    assert.equal((await f.worker.execute(f.a,'nickname_get',{})).state,'banned');
    assert.equal(f.c.banReason(f.b),null);
});
test('AC04 / malformed rule never interrupts replay recording or authorizes a sanction',async()=>{
    const f=adminFixture();
    await f.admin(true);
    for(const [i,value] of ['{','null',JSON.stringify({owner:f.owner,hash:f.env.FAIRPLAY_MODULE_SHA256,start:'0'})].entries()){
        f.c.run("UPDATE online_meta SET value=? WHERE key='fairplay_rule'",value);
        await paired(f,'badmeta'+i,i===1?f.other:f.b);
    }
    assert.equal(f.c.rows('SELECT * FROM dios_tube_replays').length,3);
    assert.equal(f.c.rows('SELECT * FROM fairplay_hits_v1').length,0);
    assert.equal(f.c.banReason(f.a),null);
});
import {createSession} from '../online_auth.mjs';
test('AC04 / authenticated clients, revocation and fresh sign-in after reversal',async()=>{
    const f=adminFixture(),{a,b,other,c,worker,env}=f;
    env.AUTH_SECRET=crypto.randomUUID()+crypto.randomUUID();
    worker.authTail=Promise.resolve();
    f.tick(Date.now()-c.now()-45000); // three 15s steps finish at wall-clock time
    const session=id=>createSession(c,id,env.AUTH_SECRET);
    const [s,s2,r]=await Promise.all([session(a),session(a),session(b)]);
    const post=(path,body,token)=>worker.fetch(new Request('https://example.com/v5/'+path,{
        method:'POST',body:JSON.stringify(body),headers:{Authorization:'Bearer '+token}
    })).then(res=>res.json());
    const check=x=>post('api',{op:'nickname_get',args:{}},x.access_token);
    assert.equal((await check(s)).error,undefined);
    await f.admin(true);
    for(let i=0;i<3;i++)await paired(f,'sessions'+i,i===1?other:b);
    for(const x of [s,s2])assert.equal((await check(x)).error,'AUTH_REQUIRED');
    assert.equal((await check(r)).error,undefined);
    await assert.rejects(()=>session(a),/ACCOUNT_BANNED/);
    assert.equal((await post('admin/online-ban',{state:'unbanned',user:a},env.ADMIN_SECRET)).state,'unbanned');
    assert.equal((await check(s)).error,'AUTH_REQUIRED');
    assert.equal((await check(await session(a))).error,undefined);
    assert.equal((await check(r)).error,undefined);
});
