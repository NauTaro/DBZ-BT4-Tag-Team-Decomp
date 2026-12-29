// Review only. A recorded input is neither an impact nor a verified reaction.
// The queue alone cannot authorize sanctions. Enforcement separately checks a verified observation.
export const reviewSchema = `
CREATE TABLE IF NOT EXISTS fairplay_review_v1(
 match_id TEXT NOT NULL REFERENCES dios_tube_replays(match_id) ON DELETE CASCADE,
 seat INTEGER NOT NULL CHECK(seat IN (0,1)), family TEXT NOT NULL,
 samples INTEGER NOT NULL, aligned INTEGER NOT NULL,
 PRIMARY KEY(match_id,seat,family)
);`;

// Internal only. Recheck eligibility even between scheduled cleanup passes.
export function reviewQueue(core, since, until, policy=null) {
    // The offline reviewer still sees the full history. Enforcing a rule
    // requires every contributing match to belong to its current interval.
    const scope=policy ? `AND m.admitted>? AND m.admitted<=m.completed
        AND (CASE f.seat WHEN 0 THEN m.a ELSE m.b END)=?` : '';
    return core.rows(`WITH eligible AS (
        SELECT f.match_id,f.family,CASE f.seat WHEN 0 THEN m.a ELSE m.b END AS subject,
            CASE f.seat WHEN 0 THEN m.b ELSE m.a END AS opponent
        FROM fairplay_review_v1 f JOIN ranked_matches m ON m.id=f.match_id
        WHERE m.completed BETWEEN ? AND ? ${scope} AND m.void=0 AND m.a<>m.b AND m.winner IN(m.a,m.b)
        AND NOT EXISTS(SELECT 1 FROM ranked_abandonments x WHERE x.match_id=m.id AND x.confirmed IS NOT NULL)
    ) SELECT subject,family,count(DISTINCT match_id) AS matches,count(DISTINCT opponent) AS opponents
      FROM eligible GROUP BY subject,family
      HAVING count(DISTINCT match_id)>=3 AND count(DISTINCT opponent)>=2`,since,until,...(policy?[policy.after,policy.subject]:[]));
}

export function analyze({build,frames:n,tracks,inputs}) {
    if(build!=='0.1.40.0-R5.4'||!Number.isInteger(n)||n<540||n>9000||
       tracks?.length!==2||tracks[0]!==n||tracks[1]!==n||
       typeof inputs!=='string'||inputs.length!==16*n||!/^[A-Za-z0-9+/]+$/.test(inputs))return [];
    const raw=atob(inputs);
    const findings=[];
    for(const seat of [0,1]){
        // Low byte of each little-endian BtlInputRecord button word.
        const key=(s,t)=>raw.charCodeAt((6*s+2)*n+4*t);
        const events=[];
        let last=0;
        for(let t=1;t<n-8;t++){
            const attack=key(1-seat,t)&12;
            if(!attack)continue;
            if(t-last>12 && attack!==12)events.push(t);
            last=t;
        }
        if(events.length<20 || new Set(events.slice(1).map((t,i)=>t-events[i])).size<6)continue;
        for(const [family,mask] of [['guard',1],['directional',24]]){
            const edge=new Uint8Array(n);
            let total=0;
            for(let t=1;t<n;t++){
                const b=key(seat,t);
                if((b&mask)===mask && (key(seat,t-1)&mask)!==mask && (b&12)!==12){
                    edge[t]=1;
                    total++;
                }
            }
            let before=0;
            const bins=new Int32Array(8);
            for(const t of events){
                for(let j=1;j<=6;j++)if(edge[t-j]){before++;break;}
                for(let j=0;j<=6;j++)if(edge[t+j]){bins[j]++;break;}
            }
            let aligned=0;
            for(let j=0;j<6;j++)aligned=Math.max(aligned,bins[j]+bins[j+1]);
            if(aligned>=events.length*.85 && aligned>=total*.75 && before<=events.length*.1)
                findings.push({seat,family,samples:events.length,aligned});
        }
    }
    return findings;
}

export function observe(core,id,record){
    for(const f of analyze(record))
        core.run('INSERT OR IGNORE INTO fairplay_review_v1 VALUES(?,?,?,?,?)',id,f.seat,f.family,f.samples,f.aligned);
}
