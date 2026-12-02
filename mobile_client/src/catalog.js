export const titles=['The Black Harvest','The Flooded Forge','The Frozen Pass','The Storm Siege'];
export const categories=['Skin','Hair','Shirt','Pants','Footwear','Gear','Hat','Companion'];
export const catalog=[
 Array.from({length:5},(_,i)=>'Male Skin'+(i+1)),Array.from({length:5},(_,i)=>'Male Hair'+(i+1)),
 ['Shirt','Shirt v2','Blue Shirt v2','Green Shirt v2','orange Shirt v2','Purple Shirt v2'],
 ['Pants','Blue Pants','Green Pants','Orange Pants','Purple Pants'],['Shoes','Boots'],["Traveler's Flask","Swift Boots Charm"],
 ["None","Chaperon","Farming Hat M","Guard Helmet","Male Blue cap","Male Green cap","Male Hat1","Male Hat10","Male Hat2","Male Hat3","Male Hat4","Male Hat5","Male Hat6","Male Hat7","Male Hat8","Male Hat9","Male Mining Helmet","Male Orange cap","Male Purple cap","Male Red cap","Male Santa hat","Pumpkin hat","Viking Helmet with horns","Viking Helmet"],
 ["None","GandalfHardcore doggy sheet 2","GandalfHardcore doggy sheet 3","GandalfHardcore doggy sheet 4","GandalfHardcore doggy sheet 5","GandalfHardcore doggy sheet","GandalfHardcore fat cat","GandalfHardcore fox","Wisp with outline"]];
export function price(c,i){if(c===5)return 150;if(!c||!i||(c<=2&&i===1))return 0;return c===4?120:c===1?60:90;}
export const layerPath=(c,id)=>'GandalfHardcore Character Asset Pack/'+['Character skin colors','Male Hair','Male Clothing','Male Clothing','Male Clothing'][c]+'/'+id+'.png';
const pack='GandalfHardcore FREE Platformer Assets/';
export const props=Object.fromEntries(['Small Tent','Large Tent','Furnace and Sawmill','Workbench','hot air balloon','Ores','Tall Grass','Decor','Weeping Willow2','Weeping Willow1','Weeping Willow3','Birch1','Birch3','Birch2','Tree1','Torch','Alchemy Decor','Large Pine Tree','Pine Trees','Tree2','Tree3','Tree4','Cooking area','House Tiles','Flowering Tree','Angel Statue','Garden Decorations','Bonsai','sun','birds1','birds2','birds3','birds4',...Array.from({length:6},(_,i)=>'cloud'+(i+1))].map(k=>[k,pack+k+'.png']));
export const skies=['Normal','Autumn','Winter'].map((s,i)=>{
 const dir=pack+'GandalfHardcore Background layers/'+s+' BG/';
 return [5,4,0,3,2,1].map(n=>dir+(n?'GandalfHardcore Background layers_layer '+n:['Background Castle ','Background Castle Autumn','Background Castle  Winter'][i])+'.png');
});
export const sheetNames=['floor','boat','wheat','campfire','campfire_with_food','animated_water_tiles','archer_red','archer_black','archer_arrow'];
