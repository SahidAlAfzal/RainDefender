import {catalog,price} from './catalog.js';
import {Capacitor} from '@capacitor/core';
const normalizeUrl=value=>value.trim().replace(/\/+$/,'');
function defaultServerUrl(){
 const configured=normalizeUrl(import.meta.env.VITE_SERVER_URL || '');
 if(configured)return configured;
 return !Capacitor.isNativePlatform() && /^https?:$/.test(location.protocol)?location.origin:'';
}
const key='rain.defender.mobile.v1';
export const fresh=()=>({name:'Traveler',difficulty:'Medium',url:defaultServerUrl(),audio:true,coins:0,endlessBest:0,owned:[],equippedHat:'None',equippedCompanion:'None',outfit:catalog.slice(0,5).map(a=>a[0]),records:Array.from({length:4},()=>({stars:0,score:0,time:0}))});
export function load(){try{const p={...fresh(),...JSON.parse(localStorage.getItem(key))};p.unlockAll=true;p.url=normalizeUrl(p.url);return p;}catch{const p=fresh();p.unlockAll=true;return p;}}
export const store=p=>localStorage.setItem(key,JSON.stringify(p));
export const owns=(p,c,i)=>!price(c,i)||p.owned.includes(catalog[c][i]);
export function score(p){return {player_name:p.name,platform:'MOB',total_stars:p.records.reduce((s,r)=>s+r.stars,0),story_score:p.records.reduce((s,r)=>s+r.score,0),endless_best:p.endlessBest};}
export function reward(p,g,won){
 let stars=0,points=0,coins=0;
 if(g.mode==='endless'){points=Math.floor(g.t)+50*g.bank+g.dodged;coins=Math.floor(points/10);p.endlessBest=Math.max(points,p.endlessBest);}
 else if(won){
  const fast=[100,115,112,105][g.chapter],r=p.records[g.chapter],pay=[0,50,100,175];
  stars=g.t<=fast&&g.hp>=.75*g.maxHP?3:g.t<=1.65*fast&&g.hp>=.5*g.maxHP?2:1;
  points=5*Math.max(0,Math.floor(2*fast-g.t))+5*g.hp+g.dodged;
  coins=Math.max(0,pay[stars]-pay[r.stars])+(r.stars?20:0);
  r.score=Math.max(r.score,points);r.stars=Math.max(r.stars,stars);r.time=Math.min(r.time||Infinity,g.t);
 }
 if(won && g.mode==="story")coins=Math.round(coins*({Easy:.8,Medium:1,Hard:1.35}[p.difficulty]??1));
 p.coins+=coins;store(p);return {stars,points,coins};
}
