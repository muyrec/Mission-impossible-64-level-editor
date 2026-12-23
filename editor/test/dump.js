// Same dump as coretest.cpp, from the web editor's mi64data.js.
// Usage: node dump.js <web editor www folder> <rom> [levels|gfx|script|sound|patch <spec>|scen [<spec>]]
const path=require('path'); if(process.argv.length<4){console.error('usage: node dump.js <www folder> <rom> [what]');process.exit(1)}
const WWW=path.resolve(process.argv[2]);
global.window=global; global.fflate=require(path.join(WWW,'lib/fflate.min.js')); global.crypto=require('crypto').webcrypto;
global.document={createElement:()=>({getContext:()=>new Proxy({},{get:()=>()=>{}}),width:0,height:0})};
require(path.join(WWW,'mi64data.js'));
const fs=require('fs');
const J=v=>v===undefined?'u':v===null?'n':(Number.isNaN(v)?'NaN':Number.isInteger(v)?String(v):v.toFixed(6));
const Q=s=>{let o='"';for(const ch of String(s==null?'':s)){const c=ch.charCodeAt(0);if(ch==='"'||ch==='\\')o+='\\'+ch;else if(c<32||c>126)o+='\\x'+c.toString(16).padStart(2,'0');else o+=ch}return o+'"'};
let crcT=null;const crc32=b=>{if(!crcT){crcT=new Uint32Array(256);for(let i=0;i<256;i++){let c=i;for(let k=0;k<8;k++)c=c&1?0xEDB88320^(c>>>1):c>>>1;crcT[i]=c>>>0}}let c=0xFFFFFFFF;for(let i=0;i<b.length;i++)c=crcT[(c^b[i])&255]^(c>>>8);return((c^0xFFFFFFFF)>>>0).toString(16).padStart(8,'0')};
const crcF=v=>crc32(Buffer.from(v?Array.from(v,f=>f.toFixed(3)+',').join(''):''));
const out=[];const P=s=>out.push(s);
(async()=>{
  await MI64.load(fs.readFileSync(process.argv[3]));
  const what=process.argv[4]||'levels', L=MI64.levels();
  if(what==='levels'){
    P('levels '+L.length);
    for(const l of L){
      P(`L ${l.pack} map ${l.map} pl ${l.placements.length} sc ${l.scripts.length} props ${l.props.length} boxes ${l.boxes.length} obj ${l.objectives.length}`);
      for(const o of l.objectives)P(' o '+Q(o));
      for(const s of l.scripts)P(` s ${s.n} cls ${J(s.cls)} kind ${J(s.kind)} size ${s.size} spawn ${J(s.spawn)} label ${Q(s.label)} place`+s.place.map(p=>' '+p).join(''));
      for(const p of l.placements)P(` p ${p.i} ${p.x} ${p.y} ${p.z} ${p.rx} ${p.ry} ${p.rz} ${Q(p.label)}`+(p.model?` model ${p.model.body} ${J(p.model.item)}`:'')+(p.roles||[]).map(r=>' |'+r).join(''));
      for(const q of l.props)P(` q ${q.script} ${q.model} ${Q(q.label)} ${J(q.place===undefined?null:q.place)} ${J(q.dx||0)} ${J(q.dy||0)} ${J(q.dz||0)} ${J(q.x||0)} ${J(q.y||0)} ${J(q.z||0)} ${J(q.ry||0)}`);
      for(const b of l.boxes)P(' b '+b.map(J).join(' '));
    }
  } else if(what==='gfx'){
    const maps=[...new Set(L.map(l=>l.map))].sort((a,b)=>a-b);
    for(const m of maps){
      const M=MI64.mesh3d(m);
      // map2d needs a canvas: rebuild its bounds the same way
      let line=`M ${m} tris ${M.tris} bbox ${M.bbox.map(J).join(' ')} tex ${M.textures.length} groups ${M.groups.length}`;
      const D=MI64.map2d(m); if(D)line+=` 2d ${D.w} ${D.h} ${J(D.x0)} ${J(D.x1)} ${J(D.z0)} ${J(D.z1)} ${D.tris}`;
      P(line);
      for(const t of M.textures)P(` t ${t.w} ${t.h} ${t.cms} ${t.cmt} ${t.alpha?1:0} ${crc32(t.rgba)}`);
      for(const g of M.groups)P(` g ${g.tex} ${g.n} ${crcF(g.pos)} ${crc32(g.col)} ${crcF(g.uv)}`);
    }
    const keys=new Set();for(const l of L){for(const p of l.placements)if(p.model){keys.add('chr_'+String(p.model.body).padStart(3,'0'));if(p.model.item!=null)keys.add('chr_'+String(p.model.item).padStart(3,'0'))}for(const q of l.props)keys.add(q.model)}
    for(const k of [...keys].sort()){const M=MI64.model(k);if(!M){P(`D ${k} null`);continue}
      P(`D ${k} tris ${M.tris} bbox ${M.bbox.map(J).join(' ')} tex ${M.textures.length}`);
      for(const g of M.groups)P(` g ${g.tex} ${g.n} ${crcF(g.pos)} ${crc32(g.col)} ${crcF(g.uv)}`)}
  } else if(what==='script'){
    for(const l of L){
      const D=MI64.dialogue(l);P(`DLG ${l.pack} lines ${D.lines.length} loose ${D.loose} size ${D.size}`);
      for(const x of D.lines)P(` d ${x.off} ${x.len} ${Q(x.text)}`+x.refs.map(r=>` ${r.k}:${r.off}:${r.n}`).join(''));
      for(const o of MI64.objectives(l))P(` ob ${o.flag} ${Q(o.text)}`);
      for(const s of l.scripts){for(const x of MI64.settings(l,s.n))P(` set ${s.n} ${x.key} ${x.v} ${x.off} ${x.n}`);P(` cc ${s.n} ${MI64.canCopy(l,s.n)?1:0}`)}
      for(const k of MI64.objectKinds(l))P(` kind ${k.v} ${k.name} ${MI64.kindModel(l,1,k.v)}`);
    }
    const C=MI64.catalog();for(const key of ['body','item','anim'])for(const e of C[key])P(`cat ${e.v} ${e.count} ${e.pack} ${Q(e.who==null?'null':e.who)}`);
    for(const l of L)if(l.pack==='0BE1E00'||l.pack==='082C0F0')for(let k=0;k<l.nScripts;k++){
      const li=MI64.decompile(MI64.recordOf(l,k),l);if(!li){P(`X ${l.pack} ${k} null`);continue}
      P(`X ${l.pack} ${k} ${li.start} ${li.end}`);
      for(const ln of li.lines)P(`  ${ln.a}${ln.label?':':''} `+ln.toks.map(t=>t.t==='s'||t.t==='v'?t.s:t.t==='n'?`{${t.v}@${t.off}/${t.n}}`:t.t==='L'?'L'+t.to:t.t==='c'?' //'+Q(t.s):'').join(''));
    }
  } else if(what==='scen'){
    const maps=[...new Set(L.map(l=>l.map))].sort((a,b)=>a-b);
    const g=v=>{if(Number.isInteger(v))return String(v);let t=v.toPrecision(6);if(t.includes('e'))return t;t=t.replace(/\.?0+$/,'');return t};
    for(const m of maps){const S=MI64.scenery(m);if(!S){P(`S ${m} null`);continue}
      P(`S ${m} pieces ${S.pieces.length} cells ${S.cells.length} named ${S.named.length}`);
      for(const p of S.pieces){const tb=Buffer.from(p.tris.map(t=>t.map(v=>g(v[0])+','+g(v[1])+','+g(v[2])+';').join('')).join(''));
        P(` p ${p.i} ${p.node} ${p.dl} ${p.end} ${p.runs.length} ${+p.lit} ${+p.dup} ${p.cell} ${p.bb.map(J).join(' ')} ${p.tris.length} ${crc32(tb)}`)}
      for(const o of S.named)P(` n ${o.k} ${o.off} ${o.name} ${o.x} ${o.y} ${o.z} ${o.ry}`);
    }
    if(process.argv[5]){
      const SE={},BE={};let cm=-1,cp=null;
      for(const line of fs.readFileSync(process.argv[5],'utf8').split('\n')){const w=line.trim().split(/\s+/),k=w[0],n=w.slice(1).map(Number);
        if(k==='map')cm=n[0];
        else if(k==='piece'){const E=SE[cm]=SE[cm]||{p:{},c:[],n:{}};const t={};if(n[1])t.dx=n[1];if(n[2])t.dy=n[2];if(n[3])t.dz=n[3];if(n[4])t.ry=n[4];if(n[5])t.hide=true;E.p[n[0]]=t}
        else if(k==='copy'){const E=SE[cm]=SE[cm]||{p:{},c:[],n:{}};const t={i:n[0]};if(n[1])t.dx=n[1];if(n[2])t.dy=n[2];if(n[3])t.dz=n[3];if(n[4])t.ry=n[4];E.c.push(t)}
        else if(k==='named'){const E=SE[cm]=SE[cm]||{p:{},c:[],n:{}};E.n[n[0]]={x:n[1],y:n[2],z:n[3],ry:n[4]}}
        else if(k==='lvl')cp=w[1];
        else if(k==='boxe'){const B=BE[cp]=BE[cp]||{e:{},d:[],a:[]};const v=n.slice(1,6);if(n[6]>=0)v[5]=n[6];B.e[n[0]]=v}
        else if(k==='boxd'){const B=BE[cp]=BE[cp]||{e:{},d:[],a:[]};B.d.push(n[0])}
        else if(k==='boxa'){const B=BE[cp]=BE[cp]||{e:{},d:[],a:[]};const v=n.slice(1,6);if(n[6]>=0)v[5]=n[6];B.a.push({s:n[0],b:v})}
      }
      for(const m of Object.keys(SE).map(Number).sort((a,b)=>a-b)){const r=MI64.mapPatch(m,SE[m]);P('MAP '+m);out.push(...r.grow,...r.file)}
      for(const l of L){const B=BE[l.pack];if(!B)continue;const r=MI64.levelPatch(l,{moved:[],deleted:[],added:[],ops:{},dlg:{},obj:null,boxes:B});P('LVL '+l.pack);out.push(...r.grow,...r.file)}
    }
  } else if(what==='patch'){
    const spec=fs.readFileSync(process.argv[5],'utf8').split('\n');const E={};let cur=null;
    for(const line of spec){const w=line.split(' ');const k=w[0];
      if(k==='lvl')cur=w[1];
      else if(k){const e=E[cur]=E[cur]||{moved:[],added:[],deleted:[],ops:{},dlg:{},obj:null};const l=L.find(x=>x.pack===cur);
        if(k==='move'){const i=+w[1];e.moved.push({i,x:+w[2],y:+w[3],z:+w[4],ry:+w[5],rx:l.placements[i].rx,rz:l.placements[i].rz})}
        else if(k==='add')e.added.push({from:+w[1],place:+w[2],x:+w[3],y:+w[4],z:+w[5],ry:+w[6]});
        else if(k==='del')e.deleted.push(+w[1]);
        else if(k==='op'){(e.ops[w[1]]=e.ops[w[1]]||{})[w[2]]={n:+w[3],v:+w[4]}}
        else if(k==='dlg')e.dlg[w[1]]=line.slice(line.indexOf(' ',4)+1);
        else if(k==='obj'){if(!e.obj)e.obj=MI64.objectives(l).map(x=>x.text);e.obj[+w[1]]=line.slice(line.indexOf(' ',4)+1)}}}
    for(const l of L){const e=E[l.pack];if(!e)continue;const r=MI64.levelPatch(l,e);out.push(...r.grow,...r.file)}
  } else if(what==='sound'){
    const S=MI64.sounds;
    for(const id of ['fx','mus']){const B=S.bank(id);P(`bank ${id} ${B.n} tbl ${B.tbl.toString(16)}`);
      for(const s of B.sounds){const pcm=S.decode(s);P(` s ${s.i} ${s.base} ${s.len} ${s.samples} ${s.tune} ${s.cents} ${crc32(new Uint8Array(pcm.buffer))}`+(s.loop?` loop ${s.loop.start} ${s.loop.end}`:''))}}
    for(const e of S.effects())P(`fx ${e.i} ${e.slot} ${e.rom} simple ${e.simple?1:0}`+(e.simple?` ${e.sound} ${e.pan} ${e.vol} ${e.note} ${e.dur}`:'')+' ['+e.sounds.map(s=>s+',').join('')+']');
    const B=S.bank('fx');
    for(const i of [0,8,40]){const E=S.adpcmEncode(S.decode(B.sounds[i]));P(`enc ${i} ${crc32(E.data)} ${crc32(new Uint8Array(E.book.buffer))}`)}
    const x=new Int16Array(5000);for(let n=0;n<5000;n++)x[n]=Math.round(12000*Math.sin(2*Math.PI*440*n/22050)*Math.exp(-n/3000));
    const E=S.adpcmEncode(x);P(`enc tone ${crc32(E.data)}`);
    const t=S.tuneFor(22050);
    const banks={fx:{5:{tune:t.tune,cents:t.cents,rep:{data:E.data,book:E.book,npred:4,samples:E.samples},loop:{start:100,end:4000}},9:{tune:-10,cents:12},12:{rep:{data:E.data,book:E.book,npred:4,samples:E.samples,rate:16000},loop:null}},mus:{3:{loop:null},2:{loop:{start:50,end:900}}}};
    const r=S.patch({banks,effects:{1:{sound:117,vol:100,dur:300},7:{note:50,pan:20}}});out.push(...r.sound,...r.rom);
  }
  process.stdout.write(out.join('\n')+'\n');
})();
