import './style.css';
import {assets} from './assets.js';
import {load,reward} from './save.js';
import {Game,sky} from './game.js';
import {UI} from './ui.js';
const canvas=document.querySelector('#world'),ctx=canvas.getContext('2d'),controls=document.querySelector('#controls'),pause=document.querySelector('#pause'),use=controls.querySelector('[data-key=use]');
ctx.imageSmoothingEnabled=false;
let game,ui,audio;
const pointers=new Map(),keyboard=new Set(),taps=new Set(),p=load();
function clear(){pointers.clear();keyboard.clear();taps.clear();for(const b of controls.querySelectorAll('button'))b.classList.remove('held');}
function showControls(on){controls.querySelector('[data-key="shield"]').hidden=!(on&&game?.siege);controls.hidden=pause.hidden=!on;clear();}
function sound(hz){if(!p.audio||!audio||audio.state!=='running')return;const o=audio.createOscillator(),g=audio.createGain();o.frequency.value=hz;g.gain.setValueAtTime(.035,audio.currentTime);g.gain.exponentialRampToValueAtTime(.001,audio.currentTime+.08);o.connect(g).connect(audio.destination);o.start();o.stop(audio.currentTime+.08);}
function suspend(){if(ui?.page!=="game"||!game||game.ended||game.paused)return;game.paused=true;showControls(false);ui.pause();}
pause.onclick=suspend;
document.querySelector('#full').onclick=async()=>{try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen();}catch{}};
document.addEventListener('pointerdown',()=>{if(p.audio&&window.AudioContext){audio??=new AudioContext();if(audio.state==='suspended')audio.resume().catch(()=>{});}});
const keyMap={ArrowLeft:'left',KeyA:'left',ArrowRight:'right',KeyD:'right',Space:'jump',ArrowUp:'jump',KeyW:'jump',ShiftLeft:'dash',ShiftRight:'dash',KeyE:'use',KeyF:'shield'};
addEventListener('keydown',e=>{if(ui?.page!=='game')return;if(e.code==='Escape'){suspend();return;}if(keyMap[e.code]){e.preventDefault();if(!e.repeat)taps.add(keyMap[e.code]);keyboard.add(keyMap[e.code]);}});
addEventListener('keyup',e=>keyboard.delete(keyMap[e.code]));
controls.onpointerdown=e=>{const b=e.target.closest('[data-key]');if(!b)return;e.preventDefault();controls.setPointerCapture(e.pointerId);pointers.set(e.pointerId,b.dataset.key);taps.add(b.dataset.key);};
controls.onpointermove=e=>{const k=pointers.get(e.pointerId);if(k==='left'||k==='right'||k==='move'){const target=document.elementFromPoint(e.clientX,e.clientY)?.closest('[data-key]')?.dataset.key;pointers.set(e.pointerId,['left','right'].includes(target)?target:'move');}};
controls.onpointerup=controls.onpointercancel=controls.onlostpointercapture=e=>pointers.delete(e.pointerId);
document.oncontextmenu=e=>{if(e.target.closest('canvas,#controls'))e.preventDefault();};
document.addEventListener('visibilitychange',()=>{if(document.hidden)suspend();});addEventListener('blur',()=>{clear();suspend();});
matchMedia('(orientation:portrait)').addEventListener('change',e=>{if(e.matches)suspend();});
async function boot(){
 await Promise.all(['700 16px Almendra','500 16px Alegreya','700 16px Alegreya'].map(font=>document.fonts.load(font)));
 await document.fonts.ready;
 const a=await assets();let last=performance.now();
 ui=new UI(a,p,(i,mode)=>{game=new Game(a,p,i,mode,(g,won)=>{showControls(false);ui.result(g,won,reward(p,g,won));},sound);if(mode==="story"){showControls(false);ui.dialogue(game,i,()=>{ui.page="game";document.querySelector("#ui").hidden=true;showControls(true);});}else showControls(true);},()=>{game.paused=false;showControls(true);},()=>{game=null;showControls(false);});
 function frame(now){let dt=Math.min(.08,(now-last)/1000);last=now;
  if(ui.page==='dialogue'){game.render(ctx);ui.reveal(dt);}
  else if(ui.page==='travel'){ui.travelFrame(ctx,dt);}
  else if(game&&['game','pause','result'].includes(ui.page)){
   const keys={};for(const k of ['left','right','jump','dash','use','shield'])keys[k]=taps.has(k)||keyboard.has(k)||[...pointers.values()].includes(k);
   while(dt>0){const step=Math.min(dt,1/120);game.step(step,keys);dt-=step;}
   taps.clear();game.render(ctx);const action=game.context();use.textContent=action||'Hold (E)';use.classList.toggle('ready',!!action);
   for(const b of controls.querySelectorAll('button'))b.classList.toggle('held',keys[b.dataset.key]);
  }else if(ui.page==='victory'){
   const t=now/1000;ctx.fillStyle='#9ebccc';ctx.fillRect(0,0,1280,720);
   a.skies[0].forEach((img,i)=>{const x=-Math.floor(t*(i+1)*1.3%2048);ctx.drawImage(img,x,-48,2048,768);ctx.drawImage(img,x+2048,-48,2048,768);
    if(i===0){ctx.drawImage(a.images.sun,940,65,80,80);for(let b=0;b<4;b++){const bird=a.images['birds'+(b+1)];ctx.drawImage(bird,(t*(24+b*3)+300*b)%1380-60,72+b*20+6*Math.sin(t+b),bird.width*3,bird.height*3);}}
   });
  }else{const t=now/1000;ctx.fillStyle='#15272d';ctx.fillRect(0,0,1280,720);sky(ctx,a,ui.page==='chapters'?1:0,t,(t*12)%1100);ctx.fillStyle='#15222a50';ctx.fillRect(0,0,1280,720);ctx.strokeStyle='#b6cbd878';ctx.lineWidth=1.5;ctx.beginPath();
   for(let i=0;i<80;i++){let x=(i*219+t*123)%1320-20,y=(i*167+t*390)%760-20;ctx.moveTo(x,y);ctx.lineTo(x+4,y+13);}ctx.stroke();ui.animate(t);}
  requestAnimationFrame(frame);
 }requestAnimationFrame(frame);
}
boot().catch(err=>{document.querySelector('#ui').textContent='Could not load game assets. '+err.message;});
if(import.meta.env.PROD&&window.isSecureContext&&'serviceWorker' in navigator)navigator.serviceWorker.register('./sw.js').catch(()=>{});
