export class AudioManager {
 constructor(manifest,profile){
  this.profile=profile;this.paths=manifest;this.buffers=new Map();
  this.music=new Audio();this.music.loop=true;this.music.volume=0;
  this.current='';this.target='';this.unlocked=false;
  const unlock=()=>{
   if(!this.context){
    this.context=new AudioContext();this.gain=this.context.createGain();
    this.gain.gain.value=.65;this.gain.connect(this.context.destination);
    for(const [id,path] of Object.entries(manifest.sfx))this.decode(id,path);
   }
   this.unlocked=true;this.context.resume().catch(()=>{});this.resume();
  };
  document.addEventListener('pointerdown',unlock);
  document.addEventListener('keydown',unlock);
  document.addEventListener('visibilitychange',()=>{
   if(document.hidden){this.music.pause();this.context?.suspend().catch(()=>{});}
   else if(this.unlocked){this.context?.resume().catch(()=>{});this.resume();}
  });
 }
 async decode(id,path){
  try{const r=await fetch('./assets/'+path);if(r.ok)this.buffers.set(id,await this.context.decodeAudioData(await r.arrayBuffer()));}catch{}
 }
 resume(){
  if(this.unlocked && this.current && this.profile.audio && !document.hidden && this.music.paused)this.music.play().catch(()=>{});
 }
 update(target,dt){
  this.target=target;
  if(this.gain)this.gain.gain.value=this.profile.audio ? .65 : 0;
  if(!this.profile.audio || document.hidden){this.music.pause();this.mutedBefore=true;return;}
  if(target!==this.current){
   this.music.volume=Math.max(0,this.music.volume-2*dt);
   if(this.music.volume>0)return;
   this.current=target;this.music.src='./assets/'+this.paths.music[target];this.resume();
  }else this.music.volume=Math.min(.35,this.music.volume+2*dt);
  if(this.mutedBefore)this.resume();
  this.mutedBefore=false;
 }
 play(id){
  const buffer=this.buffers.get(id);
  if(!this.profile.audio || document.hidden || !buffer || this.context.state!=='running')return;
  const voice=this.context.createBufferSource();voice.buffer=buffer;voice.connect(this.gain);
  voice.onended=()=>voice.disconnect();voice.start();
 }
}
