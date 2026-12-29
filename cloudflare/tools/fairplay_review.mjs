// Local operator only. Read an authorized private snapshot after AC01.
// No endpoints, names, raw inputs, account ids or writes.
import {DatabaseSync} from 'node:sqlite';
import {reviewQueue} from '../fairplay.mjs';
import {diosTubeWindow} from '../dios_tube.mjs';
if(process.argv.length!==3)throw Error('Usage: node fairplay_review.mjs snapshot.sqlite');
const db=new DatabaseSync(process.argv[2],{readOnly:true,allowExtension:false});
try{
    db.exec('PRAGMA trusted_schema=OFF;PRAGMA query_only=ON;');
    const core={rows:(q,...args)=>db.prepare(q).all(...args)};
    const {since,until}=diosTubeWindow(Date.now());
    const rows=reviewQueue(core,since,until);
    const results=rows.map(({subject,family,matches,opponents})=>({
        family,matches,opponents,
        cases:core.rows(`SELECT f.match_id,f.seat FROM fairplay_review_v1 f JOIN ranked_matches m ON m.id=f.match_id
            WHERE f.family=? AND (CASE f.seat WHEN 0 THEN m.a ELSE m.b END)=?
            AND m.completed BETWEEN ? AND ? AND m.void=0 AND m.a<>m.b AND m.winner IN (m.a,m.b)
            AND NOT EXISTS(SELECT 1 FROM ranked_abandonments x WHERE x.match_id=m.id AND x.confirmed IS NOT NULL)
            ORDER BY m.completed DESC LIMIT 10`,family,subject,since,until)
    }));
    console.log(JSON.stringify({manualReviewOnly:true,results}));
}finally{db.close();}
