const el=id=>document.getElementById(id);
const dialog=document.querySelector('dialog');
document.querySelectorAll('[data-show]').forEach(b=>b.onclick=()=>{
 el('body').replaceChildren(el(b.dataset.show).content.cloneNode(true));dialog.showModal();
 dialog.querySelector('video')?.play().catch(()=>{});
});
dialog.querySelector('.close').onclick=()=>dialog.close();
dialog.onclose=()=>el('body').replaceChildren();
dialog.onclick=e=>{
 if(e.target===dialog && !dialog.matches(':hover'))dialog.close()};
let seed=801;
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
function paint(c){
 let g=c.getContext('2d');
 let rect=(x,y,w,h,col)=>{g.fillStyle=col;g.fillRect(Math.floor(x),Math.floor(y),Math.ceil(w),Math.ceil(h))};
 let grad=(a,b,w,h,...colors)=>{let k=g.createLinearGradient(0,b,0,b+h);colors.forEach((v,i)=>k.addColorStop(i/(colors.length-1),v));rect(a,b,w,h,k)};
 return [g,rect,grad]
}
function sky(){
 seed=817;let c=el('mars'),[g,r,grad]=paint(c),m=innerWidth<=760;
 let w=c.width=Math.floor(c.clientWidth/2.5),h=c.height=Math.floor(c.clientHeight/2.5);
 let x0=w*(m?.6:.763),y0=h*(m?.705:.45),rad=Math.min(w*.33,h*.39);
 grad(0,0,w,h,'#18121e','#5b2031','#ed4826','#ff932e','#221222');
 let glow=g.createRadialGradient(x0,y0,0,x0,y0,rad*1.65);
 glow.addColorStop(0,'#ff932b');glow.addColorStop(.54,'#ff4e1277');glow.addColorStop(1,'#ff461000');r(0,0,w,h,glow);
 for(let i=0;i<w*.48;i++){let x=rand()*w,y=rand()*h*.67;r(x,y,1,1,'#ffe7d68c');if(i%29===1){r(x-1,y,3,1,'#fff3d5');r(x,y-1,1,3,'#ffcd98')}}
 for(let y=-Math.floor(rad);y<=rad;y++){
 let dx=Math.sqrt(rad*rad-y*y);
 if(y>0&&y%9<y/rad*5)continue;
 r(x0-dx,y0+y,dx*2,1,'hsl('+(37-y/rad*17)+' 100% '+(61-y/rad*17)+'%)')}
 for(let i=0;i<85;i++){let x=rand()*w,y=h*(.2+.55*rand());r(x,y,rand()*55,1+rand()*2,'#ff5f251f')}
 function peaks(base,amp,col,hi){
 let v=0;
 for(let x=0;x<w;x++){
 v=v*.92+rand()*4-2;
 let y=h*base+amp*(.54*Math.sin(x*.037)+.32*Math.sin(x*.083)+.1*Math.cos(x*.22))+v;
 r(x,y,1,h,col);if(rand()<.55)r(x,y,1,rand()*6,hi)
 }}
 peaks(.71,h*.13,'#a42e29','#e85528');peaks(.78,h*.095,'#581d2a','#92282a');
 function tower(x,y,s){
 let t='#281522';r(x,y,12*s,h,t);r(x+2*s,y-4*s,8*s,4*s,t);r(x+4*s,y-8*s,4*s,5*s,t);r(x+5*s,y-22*s,1,17*s,t);r(x+5*s,y-23*s,1,2,'#ffc077');
 for(let j=0;j<3;j++)r(x+s,y+4*j*s+2,4*s,1,'#ff582c');
 }
 for(let j=0;j<28;j++)tower(w*(.54+rand()*.5),h*(.77+.12*rand()),.3+rand()*.5);
 tower(w*.95,h*.57,1.2);tower(w*.93,h*.68,.8);tower(w*.52,h*.68,1);
 peaks(.87,h*.09,'#261522','#4f1b25');peaks(.946,h*.07,'#100f13','#291521');
 let veil=g.createLinearGradient(0,0,m?0:w,m?h:0);
 veil.addColorStop(0,'#100e14f7');veil.addColorStop(m?.46:.32,'#160f17ed');veil.addColorStop(m?.75:.68,'#190d1600');r(0,0,w,h,veil);
 grad(0,h*.85,w,h*.15,'#100f1300','#100f13');
 for(let i=0;i<60;i++){let x=rand()*w,y=h*(.71+rand()*.28);if(x>w*.5)r(x,y,1,rand()*2,'#ff652a99')}
}
sky();addEventListener('resize',sky);
{
const [g,r]=paint(el('title'));
const glyph={
 F:[127,127,96,126,126,96,96,96,96],R:[126,127,99,99,126,124,110,103,99],E:[127,127,96,126,126,96,96,127,127],D:[124,126,103,99,99,99,103,126,124],O:[62,127,99,99,99,99,99,127,62],M:[99,119,127,127,107,99,99,99,99]};
for(let [offset,col] of [[9,'#681d1e'],[5,'#dc491e'],[0,'#fff1d2']]){
 [...'FREEDOOM'].forEach((k,i)=>glyph[k].forEach((row,y)=>{for(let x=0;x<7;x++)if(row&(64>>x))r(i*59+x*7,y*8+offset,7,8,offset?col:['#fffce8','#fff8e4','#fff6de','#fff2d4','#ffefcd','#ffebc8','#ffe7bb','#ffdfae','#ffd39a'][y])}))
}}
