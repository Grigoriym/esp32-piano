(async()=>{const R=[];const ok=(n,c)=>R.push((c?'ok   ':'FAIL ')+n);const zz=ms=>new Promise(r=>setTimeout(r,ms));
const until=async(f)=>{for(let i=0;i<60;i++){if(f())return true;await zz(100);}return false;};
const btn=(root,t)=>[...root.querySelectorAll('button')].find(b=>b.textContent.startsWith(t));
const errs=[];addEventListener('error',e=>errs.push(e.message));addEventListener('unhandledrejection',e=>errs.push(''+e.reason));
try{
ok('8 buttons known',await until(()=>state&&state.buttons.every(b=>b.beat)));
btn($('buttons').children[3],'Save to list').click();ok('original saved',await until(()=>state.beats.length===1&&state.beats[0].name==='Eighties'));
$('new').click();const cell=(d,i)=>$('editor').querySelectorAll('.grid button')[d*edit.beat.steps+i];
[0,4,8,12].forEach(i=>cell(0,i).click());cell(7,3).click();cell(7,3).click();
$('editor').querySelector('.bpm').value=100;$('editor').querySelector('.bpm').dispatchEvent(new Event('input'));
ok('loud and soft',edit.beat.drums.kick==='X...X...X...X...'&&edit.beat.drums.bell[3]==='x');
btn($('editor'),'Save').click();ok('new beat',await until(()=>state.beats.length===2&&state.beats[1].name==='Beat 2'&&state.beats[1].bpm===100));ok('editor closed',$('editor').hidden);ok('saving touched no button',state.buttons.every(b=>!b.own));
let sel=$('list').children[1].querySelector('select');sel.value='6';sel.onchange();
ok('put on SAMBA',await until(()=>state.buttons[6].own&&$('buttons').children[6].querySelector('h3').textContent==='Beat 2'));
btn($('list').children[1],'Edit').click();const bars=$('editor').querySelector('select');bars.value=32;bars.onchange();
ok('two bars',edit.beat.drums.kick.length===32);btn($('editor'),'Save, also on SAMBA').click();
ok('button follows',await until(()=>state.buttons[6].beat.steps===32&&state.beats[1].steps===32));await until(()=>!busy);
btn($('list').children[1],'Duplicate').click();ok('duplicate',await until(()=>state.beats.length===3));await until(()=>!busy);
btn($('list').children[0],'Delete').click();ok('delete',await until(()=>state.beats.length===2));await until(()=>!busy&&$('toast').querySelector('button'));
$('toast').querySelector('button').click();ok('undo puts it back first',await until(()=>state.beats.length===3&&state.beats[0].name==='Eighties'));await until(()=>!busy);
btn($('buttons').children[6],'Original').click();ok('original',await until(()=>!state.buttons[6].own));await until(()=>!busy);
sel=$('list').children[1].querySelector('select');sel.value='1';sel.onchange();await until(()=>state.buttons[1].own&&!busy);
btn($('list').children[1],'Edit').click();ok('plain Save is the main one',$('editor').querySelector('button.main').textContent==='Save');await until(()=>!busy);sel=$('list').children[0].querySelector('select');sel.value='8';sel.onchange();ok('on the piano, no button',await until(()=>state.draft.own&&$('draft').textContent.includes('Eighties'))&&!state.buttons[3].own);btn($('editor'),'Listen').click();
ok('it plays',await until(()=>document.querySelectorAll('#editor .now').length>0));const a=document.querySelector('#editor .now')?.dataset.s;await zz(500);ok('playhead moves',a!==document.querySelector('#editor .now')?.dataset.s);
ok('kit has 10 sounds',kit&&kit.length===10&&kit.every(b=>Math.max(...b.getChannelData(0).slice(0,6000).map(Math.abs))>0.03));
btn($('editor'),'Stop').click();ok('stops',!playing);
}catch(e){R.push('FAIL threw '+e.stack);}
ok('no errors '+errs.join('|'),!errs.length);ok('no sideways scroll',document.documentElement.scrollWidth<=innerWidth);
await fetch('http://127.0.0.1:21998/r',{method:'POST',mode:'no-cors',body:R.join('\n')});})();
