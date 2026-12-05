if(!window.Peer){document.write('<script src="https://cdn.jsdelivr.net/npm/peerjs@1.5.4/dist/peerjs.min.js"><\/script>');}
if(!window.Peer){document.write('<script src="https://unpkg.com/peerjs@1.5.4/dist/peerjs.min.js"><\/script>');}
(function(){
if(!window.THREE)return;
var CJ=window.CJ={ready:false,cbs:[],onReady:function(f){if(CJ.ready){try{f();}catch(e){}}else CJ.cbs.push(f);}};
var D,GEO=[],MAT=[],CL={},SC=1.8/3.29,IB,TXI=[],SPL=null,KR=0.04612548276782036;
function ab(s){var b=atob(s),n=b.length,u=new Uint8Array(n);for(var i=0;i<n;i++)u[i]=b.charCodeAt(i);return u.buffer;}
function clamp(v,a,b){return v<a?a:(v>b?b:v);}
function adf(a,b){var d=b-a;while(d>Math.PI)d-=2*Math.PI;while(d<-Math.PI)d+=2*Math.PI;return d;}
function now2(){return (window.performance&&performance.now)?performance.now():Date.now();}
function sm(a,b,x){var t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t);}
function lerp(a,b,t){return a+(b-a)*t;}
var V=THREE.Vector3,Q=THREE.Quaternion;
var P=new V(),Sp=new V(),Gp=new V(),Rw=new V(),Lw=new V(),T1=new V(),T2=new V(),T3=new V(),
    pS=new V(),pE=new V(),pH=new V(),dd=new V(),pv=new V(),el=new V(),tg=new V(),pl=new V(),
    p0=new V(),p1=new V(),v1=new V(),v2=new V(),YA=new V(0,1,0),AX=new V(),
    q1=new Q(),q2=new Q(),q3=new Q(),qG=new Q(),qU=new Q(),qV=new Q(),qI=new Q(),qa=new Q(),eu=new THREE.Euler();
var pRt=new V(),pLt=new V();
function rotW(b,q){b.parent.getWorldQuaternion(q2);q3.copy(q2).invert();q3.multiply(q).multiply(q2);b.quaternion.premultiply(q3);b.updateMatrixWorld(true);}
function aimB(b,ch,to,f){
  b.getWorldPosition(p0);ch.getWorldPosition(p1);v1.subVectors(p1,p0).normalize();v2.subVectors(to,p0).normalize();
  q1.setFromUnitVectors(v1,v2);if(f!==undefined&&f<1){qI.set(0,0,0,1);qI.slerp(q1,f);q1.copy(qI);}
  rotW(b,q1);
}
function reach(u,f,h,target,pole){
  u.getWorldPosition(pS);f.getWorldPosition(pE);h.getWorldPosition(pH);
  var l1=pS.distanceTo(pE),l2=pE.distanceTo(pH);
  dd.subVectors(target,pS);var dist=clamp(dd.length(),Math.abs(l1-l2)+.02,(l1+l2)*.995);dd.normalize();
  var a=(l1*l1-l2*l2+dist*dist)/(2*dist),hh=Math.sqrt(Math.max(0,l1*l1-a*a));
  pv.copy(pole).addScaledVector(dd,-pole.dot(dd));if(pv.lengthSq()<1e-6)pv.set(0,-1,0);pv.normalize();
  el.copy(pS).addScaledVector(dd,a).addScaledVector(pv,hh);
  tg.copy(pS).addScaledVector(dd,dist);
  aimB(u,f,el);
  aimB(f,h,tg);
}
function splitBody(g){
  var pos=g.attributes.position.array,ix=g.index.array,T=[[],[],[]],t;
  for(t=0;t<ix.length;t+=3){var cx=Math.abs((pos[ix[t]*3]+pos[ix[t+1]*3]+pos[ix[t+2]*3])/3*KR),k=cx<.4?0:(cx<1.28?1:2);T[k].push(ix[t],ix[t+1],ix[t+2]);}
  return T.map(function(a){var ng=new THREE.BufferGeometry();['position','normal','uv','skinIndex','skinWeight'].forEach(function(n){ng.setAttribute(n,g.getAttribute(n));});ng.setIndex(new THREE.BufferAttribute(new Uint16Array(a),1));return ng;});
}
function init(){
  D=JSON.parse(document.getElementById('cjdata').textContent);
  D.meshes.forEach(function(m){
    var g=new THREE.BufferGeometry();
    g.setAttribute('position',new THREE.BufferAttribute(new Float32Array(ab(m.pos)),3));
    g.setAttribute('normal',new THREE.BufferAttribute(new Float32Array(ab(m.nor)),3));
    g.setAttribute('uv',new THREE.BufferAttribute(new Float32Array(ab(m.uv)),2));
    var j8=new Uint8Array(ab(m.jnt)),j16=new Uint16Array(j8.length);j16.set(j8);
    g.setAttribute('skinIndex',new THREE.BufferAttribute(j16,4));
    g.setAttribute('skinWeight',new THREE.BufferAttribute(new Float32Array(ab(m.wgt)),4));
    g.setIndex(new THREE.BufferAttribute(new Uint16Array(ab(m.idx)),1));
    GEO.push(g);
  });
  SPL=splitBody(GEO[0]);
  IB=new Float32Array(ab(D.ibm));
  for(var nm in D.clips){
    var c=D.clips[nm],tr=[];
    c.tr.forEach(function(t){
      var times=new Float32Array(ab(t.t)),vals=new Float32Array(ab(t.v)),name=D.nodes[t.k].n;
      tr.push(t.p==='q'?new THREE.QuaternionKeyframeTrack(name+'.quaternion',times,vals):new THREE.VectorKeyframeTrack(name+'.position',times,vals));
    });
    CL[nm]=new THREE.AnimationClip(nm,c.dur,tr);
  }
  var left=D.images.length,TX=TXI;
  function done(){
    D.mats.forEach(function(ti){MAT.push(new THREE.MeshLambertMaterial({map:TX[D.tex[ti]],skinning:true,side:THREE.DoubleSide,color:0xdddddd}));});
    CJ.ready=true;var l=CJ.cbs;CJ.cbs=[];l.forEach(function(f){try{f();}catch(e){}});
  }
  D.images.forEach(function(s,i){
    var im=new Image(),t=new THREE.Texture(im);t.flipY=false;t.wrapS=t.wrapT=THREE.RepeatWrapping;TX[i]=t;
    im.onload=function(){t.needsUpdate=true;if(--left===0)done();};
    im.onerror=function(){if(--left===0)done();};
    im.src='data:image/png;base64,'+s;
  });
}
// ===== UNIFORMES: pinta as texturas do CJ (camisa, calça, botas, luvas, tom de pele) =====
var TONES=[[1,1,1],[1.38,1.3,1.22],[1.8,1.58,1.42],[.8,.78,.76]];
var CAMO=[[44,54,26],[84,98,52],[122,112,72],[32,38,20]];
var VS={
  patrulha:{sh:[132,168,214],pa:[36,48,80],bt:[24,24,26],gl:null,txt:'GUARDA',bdg:1,col:[236,240,248]},
  policial:{sh:[32,62,122],pa:[26,40,80],bt:[18,18,20],gl:null,txt:'POLÍCIA',bdg:1,col:[240,244,252]},
  militar:{sh:null,pa:null,camo:1,bt:[56,42,28],gl:[44,48,32],txt:'EXÉRCITO',bdg:0,col:[230,226,200]},
  swat:{sh:[34,38,46],pa:[40,44,52],bt:[14,14,16],gl:[20,20,22],txt:'SWAT',bdg:0,col:[240,240,240]},
  pesado:{sh:[48,51,58],pa:[52,56,64],bt:[16,16,18],gl:[18,18,20],txt:'',bdg:0,col:[200,200,200]}
};
function cl(v){return v<0?0:(v>255?255:v);}
function hs(x,y){var h=Math.imul(x|0,374761393)^Math.imul(y|0,668265263);h=Math.imul(h^(h>>>13),1274126177);return((h^(h>>>16))>>>0&255)/255;}
function camoAt(x,y){var v=Math.sin(x*.19+Math.sin(y*.11)*2.2)+Math.sin(y*.17+Math.sin(x*.13)*2.4)+Math.sin((x+y)*.09)*.8;return v>1.1?CAMO[3]:(v>.2?CAMO[2]:(v>-.7?CAMO[1]:CAMO[0]));}
function cvs(w,h){var c=document.createElement('canvas');c.width=w;c.height=h;return c;}
function toTex(c){var t=new THREE.CanvasTexture(c);t.flipY=false;t.wrapS=t.wrapT=THREE.RepeatWrapping;return t;}
function srcCanvas(i){var im=TXI[i].image,c=cvs(im.width,im.height);c.getContext('2d').drawImage(im,0,0);return c;}
function paintUpper(sp,tn){
  var c=srcCanvas(0),W=c.width,H=c.height,x=c.getContext('2d'),id=x.getImageData(0,0,W,H),d=id.data,g=TONES[tn||0],px,py,i,r,gg,b,lum,s,base;
  for(py=0;py<H;py++)for(px=0;px<W;px++){
    i=(py*W+px)*4;r=d[i];gg=d[i+1];b=d[i+2];lum=r*.3+gg*.59+b*.11;
    if(lum<22)continue;
    var hand=py>=62&&py<108&&(px<66||(px>=90&&px<168)),arm=py<62,tank=lum>105&&b>r-12;
    if(hand){
      if(sp.gl){s=.5+lum/150;d[i]=cl(sp.gl[0]*s);d[i+1]=cl(sp.gl[1]*s);d[i+2]=cl(sp.gl[2]*s);}
      else{d[i]=cl(r*g[0]);d[i+1]=cl(gg*g[1]);d[i+2]=cl(b*g[2]);}
    }else if(arm||py>=96){
      var neck=!arm&&!tank&&py<142&&((px>=46&&px<102)||(px>=160&&px<226));
      if(neck){d[i]=cl(r*g[0]);d[i+1]=cl(gg*g[1]);d[i+2]=cl(b*g[2]);}
      else{
        base=sp.camo?camoAt(px,py):sp.sh;
        s=tank?(.62+.55*Math.min(1,lum/235)):(.9+.08*Math.sin(px*.7)*Math.sin(py*.5));
        s*=.93+.14*hs(px,py);
        d[i]=cl(base[0]*s);d[i+1]=cl(base[1]*s);d[i+2]=cl(base[2]*s);
      }
    }else{d[i]=cl(r*g[0]);d[i+1]=cl(gg*g[1]);d[i+2]=cl(b*g[2]);}
  }
  x.putImageData(id,0,0);
  // golas, distintivo, faixa de nome, letreiro nas costas
  if(sp.bdg){
    x.fillStyle='rgba(235,235,240,.9)';x.fillRect(48,96,52,5);       // gola
    x.fillStyle='#d9b23a';x.beginPath();x.arc(92,152,7,0,6.3);x.fill();x.strokeStyle='#7a5d12';x.lineWidth=1.4;x.stroke();
    x.fillStyle='#fff3b0';x.beginPath();x.arc(92,152,3,0,6.3);x.fill();
    x.fillStyle='rgba(15,15,20,.85)';x.fillRect(28,149,32,7);x.fillStyle='#e8e8e8';x.fillRect(30,151,28,1.6);
  }
  if(sp.camo){x.fillStyle='rgba(20,20,14,.8)';x.fillRect(28,149,32,7);x.fillStyle='#d8d2a0';x.fillRect(30,151,28,1.6);}
  if(sp.txt){x.fillStyle='rgb('+sp.col.join(',')+')';x.font='bold 19px Arial,sans-serif';x.textAlign='center';x.textBaseline='middle';x.fillText(sp.txt,192,182);}
  return toTex(c);
}
function paintHead(tn){
  if(!tn)return TXI[1];
  var c=srcCanvas(1),W=c.width,H=c.height,x=c.getContext('2d'),id=x.getImageData(0,0,W,H),d=id.data,g=TONES[tn],i;
  for(i=0;i<d.length;i+=4){d[i]=cl(d[i]*g[0]);d[i+1]=cl(d[i+1]*g[1]);d[i+2]=cl(d[i+2]*g[2]);}
  x.putImageData(id,0,0);return toTex(c);
}
function paintShoes(sp){
  var c=srcCanvas(2),W=c.width,H=c.height,x=c.getContext('2d'),id=x.getImageData(0,0,W,H),d=id.data,i,lum,s;
  for(i=0;i<d.length;i+=4){lum=d[i]*.3+d[i+1]*.59+d[i+2]*.11;s=.55+lum/110;d[i]=cl(sp.bt[0]*s);d[i+1]=cl(sp.bt[1]*s);d[i+2]=cl(sp.bt[2]*s);}
  x.putImageData(id,0,0);return toTex(c);
}
function paintLegs(sp){
  var c=srcCanvas(3),W=c.width,H=c.height,x=c.getContext('2d'),id=x.getImageData(0,0,W,H),d=id.data,px,py,i,lum,s,base;
  for(py=0;py<H;py++)for(px=0;px<W;px++){
    i=(py*W+px)*4;lum=d[i]*.3+d[i+1]*.59+d[i+2]*.11;
    if(py>=9&&py<28){ if(lum>125)continue; d[i]=20;d[i+1]=18;d[i+2]=18;continue; }   // cinto preto (fivela mantida)
    s=Math.max(.8,Math.min(1.7,lum/55))*(.94+.12*hs(px,py));
    base=sp.camo?camoAt(px*1.3,py*1.3):sp.pa;
    d[i]=cl(base[0]*s);d[i+1]=cl(base[1]*s);d[i+2]=cl(base[2]*s);
  }
  x.putImageData(id,0,0);return toTex(c);
}
var VT={};
function paintVariant(key,tn){
  var k=key+'_'+(tn||0);if(VT[k])return VT[k];var sp=VS[key];
  return (VT[k]=[paintUpper(sp,tn),paintHead(tn),paintShoes(sp),paintLegs(sp)]);
}
function vmats(key,tn){
  var T=paintVariant(key,tn),m=[],i;
  for(i=0;i<4;i++)m.push(new THREE.MeshLambertMaterial({map:T[i],skinning:true,side:THREE.DoubleSide,color:0xdddddd}));
  return m;
}

// ===== ACESSÓRIOS (bonés, capacetes, coletes...) presos aos ossos =====
var GC={},CAMT=null;
function gk(k,f){return GC[k]||(GC[k]=f());}
function camoTex(){
  if(CAMT)return CAMT;var c=cvs(64,64),x=c.getContext('2d'),px,py,b;
  var id=x.createImageData(64,64);
  for(py=0;py<64;py++)for(px=0;px<64;px++){b=camoAt(px*1.6,py*1.6);var i=(py*64+px)*4;id.data[i]=b[0];id.data[i+1]=b[1];id.data[i+2]=b[2];id.data[i+3]=255;}
  x.putImageData(id,0,0);CAMT=new THREE.CanvasTexture(c);CAMT.wrapS=CAMT.wrapT=THREE.RepeatWrapping;return CAMT;
}
function attach(av,bone,mesh){
  mesh.updateMatrix();av.updateMatrixWorld(true);bone.updateWorldMatrix(true,false);
  var inv=new THREE.Matrix4().copy(bone.matrixWorld).invert(),des=new THREE.Matrix4().multiplyMatrices(av.matrixWorld,mesh.matrix);
  mesh.matrix.multiplyMatrices(inv,des);mesh.matrixAutoUpdate=false;bone.add(mesh);
}
function addAcc(key,av,bi,ms){
  function M(c,o){var m=new THREE.MeshLambertMaterial(o?Object.assign({color:c},o):{color:c});ms.push(m);return m;}
  function box(w,h,d,m,x,y,z,bn,rx){var q=new THREE.Mesh(gk('b'+w+'_'+h+'_'+d,function(){return new THREE.BoxGeometry(w,h,d);}),m);q.position.set(x,y,z);if(rx)q.rotation.x=rx;attach(av,bi[bn],q);return q;}
  function cyl(r1,r2,h,m,x,y,z,bn){var q=new THREE.Mesh(gk('c'+r1+'_'+r2+'_'+h,function(){return new THREE.CylinderGeometry(r1,r2,h,16);}),m);q.position.set(x,y,z);attach(av,bi[bn],q);return q;}
  function dome(r,th,m,x,y,z,sz,bn){var q=new THREE.Mesh(gk('d'+r+'_'+th,function(){return new THREE.SphereGeometry(r,16,10,0,6.2832,0,th);}),m);q.position.set(x,y,z);q.scale.z=sz||1;attach(av,bi[bn],q);return q;}
  function ball(r,m,x,y,z,sx,sy,sz,bn){var q=new THREE.Mesh(gk('s'+r,function(){return new THREE.SphereGeometry(r,12,8);}),m);q.position.set(x,y,z);q.scale.set(sx,sy,sz);attach(av,bi[bn],q);return q;}
  var blk=M(0x121316),gold=M(0xd9b23a);
  if(key==='policial'||key==='patrulha'){
    var cc=key==='policial'?0x14224a:0x1a2c52,capM=M(cc);
    cyl(.108,.116,.075,capM,0,1.775,-.04,'Head');cyl(.123,.123,.016,capM,0,1.81,-.04,'Head');
    box(.15,.01,.075,M(0x0b0c0e),0,1.742,-.17,'Head',.2);box(.034,.04,.01,gold,0,1.775,-.152,'Head');
    box(.33,.05,.235,blk,0,1.07,-.05,'Hips');box(.05,.13,.07,blk,.17,1.0,-.05,'Hips');
    box(.035,.07,.025,blk,-.12,1.40,-.18,'Spine2');
  }else if(key==='swat'){
    var hm=M(0x15171b);
    dome(.125,1.32,hm,0,1.69,-.04,1.05,'Head');box(.05,.04,.04,blk,0,1.765,-.16,'Head');
    box(.158,.034,.03,M(0x0a0a0c,{emissive:0x0a1a22}),0,1.688,-.15,'Head');
    box(.16,.075,.075,blk,0,1.625,-.115,'Head');
    var vs=M(0x23272e);box(.385,.36,.27,vs,0,1.33,-.045,'Spine1');
    for(var i=-1;i<=1;i++)box(.075,.1,.045,M(0x2d323b),i*.09,1.25,-.19,'Spine1');
    box(.33,.05,.235,blk,0,1.07,-.05,'Hips');
  }else if(key==='militar'){
    var cm=M(0xffffff,{map:camoTex()}),ol=M(0x4a5530);
    dome(.126,1.32,cm,0,1.69,-.04,1.05,'Head');
    box(.385,.36,.27,ol,0,1.33,-.045,'Spine1');
    for(var j=-1;j<=1;j++)box(.07,.1,.045,M(0x3d4626),j*.09,1.25,-.19,'Spine1');
    box(.27,.32,.13,M(0x3b4426),0,1.34,.15,'Spine1');box(.33,.05,.235,M(0x2a2a1c),0,1.07,-.05,'Hips');
  }else if(key==='pesado'){
    var hh=M(0x1b1e24);
    dome(.138,2.0,hh,0,1.69,-.04,1.05,'Head');
    box(.17,.07,.05,M(0x050506,{emissive:0x300606}),0,1.665,-.155,'Head');
    box(.17,.075,.08,blk,0,1.605,-.115,'Head');
    box(.42,.43,.3,M(0x3b414a),0,1.32,-.045,'Spine1');
    box(.34,.1,.06,M(0x2a2e35),0,1.16,-.2,'Spine1');
    ball(.088,M(0x30353d),-.215,1.5,0,1,.75,1,'Spine2');ball(.088,M(0x30353d),.215,1.5,0,1,.75,1,'Spine2');
    box(.34,.05,.235,blk,0,1.07,-.05,'Hips');
  }
}

var gmat=null,magM=null;
CJ.make=function(opt,oft){
  opt=opt||{};var BX=opt.v==='pesado'?1.12:1,MT=null,AMS=[];if(opt.v&&VS[opt.v])MT=vmats(opt.v,opt.tone|0);
  var av=new THREE.Group(),mod=new THREE.Group();mod.scale.set(SC*BX,SC,SC*BX);mod.rotation.y=Math.PI;av.add(mod);
  var ob=[],bi={};
  D.nodes.forEach(function(n,i){
    var o;
    if(n.m){o=new THREE.Group();o.matrix.fromArray(n.m);o.matrixAutoUpdate=false;}
    else{o=new THREE.Bone();o.position.fromArray(n.t);o.quaternion.fromArray(n.r);o.scale.fromArray(n.s);}
    o.name=n.n;ob.push(o);bi[n.n]=o;(n.p<0?mod:ob[n.p]).add(o);
  });
  var bones=D.joints.map(function(k){return ob[k];}),inv=[];
  for(var i=0;i<bones.length;i++)inv.push(new THREE.Matrix4().fromArray(IB,i*16));
  var sk=new THREE.Skeleton(bones,inv);
  av.updateMatrixWorld(true);
  var bm={};
  function addM(g,mi,nm){var m=new THREE.SkinnedMesh(g,(MT||MAT)[D.meshes[mi].mat]);m.frustumCulled=false;m.castShadow=true;mod.add(m);m.updateMatrixWorld(true);m.bind(sk,new THREE.Matrix4());bm[nm]=m;}
  if(MT)addM(GEO[0],0,'torso');   // policiais/soldados: corpo inteiro (não vestem roupas do catálogo)
  else{addM(SPL[0],0,'torso');addM(SPL[1],0,'arms');addM(SPL[2],0,'hands');}
  addM(GEO[1],1,'head');addM(GEO[2],2,'shoes');addM(GEO[3],3,'legs');
  if(opt.v&&VS[opt.v])addAcc(opt.v,av,bi,AMS);
  if(!gmat){gmat=new THREE.MeshLambertMaterial({color:0x23262b});magM=new THREE.MeshLambertMaterial({color:0x15171a});}
  var gn=new THREE.Group();av.add(gn);
  function bx(w,h,d,x,y,z){var m=new THREE.Mesh(new THREE.BoxGeometry(w,h,d),gmat);m.position.set(x,y,z);gn.add(m);}
  bx(.07,.11,.6,0,0,-.12);bx(.035,.035,.32,0,.025,-.46);bx(.05,.16,.07,0,-.12,.06);bx(.06,.1,.2,0,-.015,.32);
  var mag=new THREE.Mesh(new THREE.BoxGeometry(.045,.13,.07),magM);mag.visible=false;av.add(mag);
  var aim=new THREE.Object3D();
  var RR={av:av,body:new THREE.Object3D(),up:new THREE.Object3D(),hd:new THREE.Object3D(),aL:new THREE.Object3D(),aR:new THREE.Object3D(),
          lL:new THREE.Object3D(),lR:new THREE.Object3D(),aim:aim,gn:gn,fl:null,ms:(MT||[]).concat(AMS),cj:drv(av,mod,bi,gn,mag,aim)};
  RR.mod=mod;RR.sk=sk;RR.bm=bm;if(oft&&CJ.dress)CJ.dress(RR,oft);return RR;
};
function drv(av,mod,bi,gn,mag,aim){
  var mx=new THREE.AnimationMixer(mod),act={};
  ['Idle','Walking','Running','Crouch_Idle','Crouched_W','Jump','Die'].forEach(function(n){var a=mx.clipAction(CL[n]);a.play();a.setEffectiveWeight(0);act[n]=a;});
  act.Jump.setEffectiveTimeScale(0);act.Die.setEffectiveTimeScale(0);
  ['Driving','Sitting_Idle','Hit'].forEach(function(n){if(!CL[n])return;var a=mx.clipAction(CL[n]);a.play();a.setEffectiveWeight(0);act[n]=a;});
  if(act.Hit)act.Hit.setEffectiveTimeScale(0);
  var st={fy:0,pp:new V(),has:false,sp:0,md:0,back:false,cb:0,jw:0,dw:0,airT:0,landT:9,wasAir:false,dieT:0,tw:0,aks:0,hy:0,init:false,mg:0,pw:0,pt:0};
  var hips=bi.Hips,sp0=bi.Spine,sp1=bi.Spine1,sp2=bi.Spine2,hd=bi.Head,neck=bi.Neck;
  var RA=bi.RightArm,RF=bi.RightForeArm,RH=bi.RightHand,LA=bi.LeftArm,LF=bi.LeftForeArm,LH=bi.LeftHand,RI=bi.RightHandIndex1,LI=bi.LeftHandIndex1;
  var poleR=new V(),poleL=new V();
  function lg(x,y,z,o){o.set(x,y,z).applyQuaternion(qG).add(Gp);return o;}
  return {face:function(y){st.fy=y;st.init=true;},upd:function(dt,o){
    dt=clamp(dt,.0001,.1);var raw=!!o.raw;
    av.updateWorldMatrix(true,false);P.setFromMatrixPosition(av.matrixWorld);
    var v=0;
    if(st.has&&!raw){var dx=P.x-st.pp.x,dz=P.z-st.pp.z,d0=Math.hypot(dx,dz);if(d0<3){v=d0/dt;if(v>.8)st.md=Math.atan2(-dx,-dz);}}
    st.pp.copy(P);st.has=true;st.sp+=(v-st.sp)*Math.min(1,dt*10);
    var aimOn=!!o.aimOn,u=st.sp;
    if(raw)st.fy=av.rotation.y;
    else{
      if(!st.init){st.fy=o.yaw;st.init=true;}
      var ty=st.fy;
      if(aimOn){if(u>1){var rel=adf(o.yaw,st.md);ty=Math.abs(rel)<1.9?o.yaw+rel*.6:o.yaw;}else ty=o.yaw;}
      else if(u>1)ty=st.md;else if(o.face)ty=o.yaw;
      if(!o.dead)st.fy+=adf(st.fy,ty)*Math.min(1,dt*(aimOn?14:9));
      var ph=adf(st.fy,st.md);
      if(u>1){if(Math.abs(ph)>2)st.back=true;else if(Math.abs(ph)<1.7)st.back=false;}
      av.rotation.y=st.fy;av.rotation.x=0;if(!o.keepY)av.position.y=0;
    }
    var dir=st.back?-1:1;
    // ---- pesos das animações ----
    var crouch=!!o.crouch,dead=!!o.dead;
    st.cb+=((crouch?1:0)-st.cb)*Math.min(1,dt*9);
    var air=!!o.air&&!dead;
    if(air&&!st.wasAir)st.airT=0;
    if(air)st.airT+=dt;else{if(st.wasAir)st.landT=0;st.landT+=dt;}
    st.wasAir=air;
    var jtT=(air||st.landT<.22)?1:0;
    st.jw+=(jtT-st.jw)*Math.min(1,dt*(jtT?14:9));
    act.Jump.time=air?Math.min(st.airT,.62):Math.min(.62+st.landT,.86);
    if(dead){st.dieT+=dt;}else st.dieT=0;
    st.dw+=((dead?1:0)-st.dw)*Math.min(1,dt*8);
    act.Die.time=Math.min(st.dieT,2.6);
    var wi=1-sm(.2,1,u),wr=sm(3.2,5,u),ww=sm(.2,1,u)*(1-wr);
    var cw=sm(.2,1.2,u),cb=st.cb,gw=(1-st.jw)*(1-st.dw);
    var W={Idle:wi*(1-cb)*gw,Walking:ww*(1-cb)*gw,Running:wr*(1-cb)*gw,Crouch_Idle:(1-cw)*cb*gw,Crouched_W:cw*cb*gw,Jump:st.jw*(1-st.dw),Die:st.dw},tot=0,k;
    if(act.Driving)W.Driving=0;if(act.Sitting_Idle)W.Sitting_Idle=0;if(act.Hit)W.Hit=0;
    var sk0=clamp(o.seat||0,0,1);
    if(sk0>0&&!dead){var sa=(o.seatAnim==='Sitting_Idle'&&act.Sitting_Idle)?'Sitting_Idle':(act.Driving?'Driving':'');if(sa){for(k in W)W[k]*=(1-sk0);W[sa]=sk0;}}
    if(!dead&&o.hit>=0&&act.Hit&&sk0<.5){var hw=Math.sin(Math.min(1,o.hit)*Math.PI);for(k in W)W[k]*=(1-hw);W.Hit=hw;act.Hit.time=Math.min(.6,o.hit*.6);}
    for(k in W)tot+=W[k];if(tot<1e-4){W.Idle=1;tot=1;}
    for(k in W)act[k].setEffectiveWeight(W[k]/tot);
    act.Walking.setEffectiveTimeScale(dir*clamp(.55+u*.4,.6,1.9));
    act.Running.setEffectiveTimeScale(dir*clamp(.85+.14*u,.9,2.2));
    act.Crouched_W.setEffectiveTimeScale(dir*clamp(.5+u*.45,.6,1.6));
    mx.update(dt);
    av.updateMatrixWorld(true);
    // ---- quadril: centraliza no eixo, tira a subida do pulo (a física do jogo já sobe) ----
    T1.setFromMatrixPosition(hips.matrixWorld);mod.worldToLocal(T1);
    var hy=T1.y-st.jw*Math.max(0,T1.y-1.78)*.85;
    T2.set(T1.x*st.dw,hy,T1.z*st.dw);mod.localToWorld(T2);hips.parent.worldToLocal(T2);hips.position.copy(T2);hips.updateMatrixWorld(true);
    if(dead||st.dw>.3){gn.visible=false;mag.visible=false;return;}
    // ---- tronco: torção + pitch de mira ----
    var look=clamp(o.look||0,-1.2,1.2),twT=aimOn?clamp(adf(st.fy,o.yaw),-1.3,1.3):0;
    if(raw)twT=0;
    st.tw+=(twT-st.tw)*Math.min(1,dt*14);
    // torção do tronco no soco (ombro de quem bate vai pra frente)
    var pnx=(!raw&&o.pn>=0)?o.pn:-1,ptT=0;
    if(pnx>=0)ptT=(o.ph?-1:1)*.55*(pnx<.2?-.4*sm(0,.2,pnx):(pnx<.42?lerp(-.4,1,sm(.2,.42,pnx)):(pnx<.58?1:1-sm(.58,1,pnx))));
    st.pt+=(ptT-st.pt)*Math.min(1,dt*22);var ptw=st.pt;
    var psi=st.fy+st.tw,lk=look*(aimOn?1:.5);
    AX.set(Math.cos(psi),0,-Math.sin(psi));
    var ws=[.28,.32,.3],bs=[sp0,sp1,sp2];
    for(var i=0;i<3;i++){q1.setFromAxisAngle(YA,(st.tw+ptw)*ws[i]);qa.setFromAxisAngle(AX,lk*.5*ws[i]*1.2);qa.multiply(q1);rotW(bs[i],qa);}
    q1.setFromAxisAngle(YA,st.tw*.1);qa.setFromAxisAngle(AX,lk*.35);qa.multiply(q1);rotW(hd,qa);
    if(!o.hold||raw){gn.visible=false;mag.visible=false;return;}
    // ---- empurrão (modo zumbi): as duas mãos espalmadas empurram para a frente ----
    var psx=(!raw&&o.ps>=0)?o.ps:-1;
    st.psw=(st.psw||0);st.psw+=(((psx>=0)?1:0)-st.psw)*Math.min(1,dt*(psx>=0?22:10));
    if(st.psw>.02&&(st.pw||0)<.3){
      var pe2=psx<0?0:(psx<.25?-.35*sm(0,.25,psx):(psx<.5?lerp(-.35,1,sm(.25,.5,psx)):(psx<.68?1:1-sm(.68,1,psx)))),e3=Math.max(pe2,0),zz=pe2<0?lerp(-.2,-.12,-pe2/.35):lerp(-.2,-.7,e3);
      sp2.getWorldPosition(Sp);
      eu.set(0,psi,0,'YXZ');qU.setFromEuler(eu);
      pRt.set(lerp(.2,.12,e3),lerp(-.1,.04,e3),zz);pLt.set(-lerp(.2,.12,e3),lerp(-.1,.04,e3),zz);
      pRt.applyQuaternion(qU).add(Sp);pLt.applyQuaternion(qU).add(Sp);
      var bw2=Math.min(1,st.psw*1.15);
      RH.getWorldPosition(p0);Rw.copy(p0).lerp(pRt,bw2);
      LH.getWorldPosition(p1);Lw.copy(p1).lerp(pLt,bw2);
      poleR.set(.75,-.7,.1).applyAxisAngle(YA,psi);poleL.set(-.75,-.7,.1).applyAxisAngle(YA,psi);
      reach(RA,RF,RH,Rw,poleR);reach(LA,LF,LH,Lw,poleL);
      gn.visible=false;mag.visible=false;return;
    }
    // ---- soco (guarda de boxe + jab/direto alternados), mãos por IK ----
    st.pw+=(((pnx>=0)?1:0)-st.pw)*Math.min(1,dt*(pnx>=0?20:11));
    if(st.pw>.02){
      var ph1=o.ph?1:0,sg=ph1?-1:1,pp=pnx>=0?pnx:1,e,psiP=psi+ptw*.9,bob=Math.sin(now2()*.006)*.008*(1-st.pw*.5),gxo=-sg*.19;
      if(pp<.2)e=-.4*sm(0,.2,pp);else if(pp<.42)e=lerp(-.4,1,sm(.2,.42,pp));else if(pp<.58)e=1;else e=1-sm(.58,1,pp);
      sp2.getWorldPosition(Sp);
      eu.set(0,psiP,0,'YXZ');qU.setFromEuler(eu);
      var hx=sg*lerp(.17,.05,e),hy=lerp(-.12,-.03,e)+bob,hz=lerp(-.27,-.66,e);
      if(ph1){pLt.set(hx,hy,hz);pRt.set(gxo,-.08+bob,-.3);}else{pRt.set(hx,hy,hz);pLt.set(gxo,-.08+bob,-.3);}
      pRt.applyQuaternion(qU).add(Sp);pLt.applyQuaternion(qU).add(Sp);
      var bw=Math.min(1,st.pw*1.15);
      RH.getWorldPosition(p0);Rw.copy(p0).lerp(pRt,bw);
      LH.getWorldPosition(p1);Lw.copy(p1).lerp(pLt,bw);
      poleR.set(.55,-1,.2).applyAxisAngle(YA,psiP);poleL.set(-.55,-1,.2).applyAxisAngle(YA,psiP);
      reach(RA,RF,RH,Rw,poleR);reach(LA,LF,LH,Lw,poleL);
      gn.visible=false;mag.visible=false;return;
    }
    // ---- braços seguram a arma (IK) ----
    st.aks+=((aimOn?1:0)-st.aks)*Math.min(1,dt*10);
    var ak=st.aks,gp=aim.rotation.x,mel=!!o.mel,rl=o.rl>=0?o.rl:-1,sw=o.swing>=0?o.swing:-1,roll=0,gpx=0;
    if(rl>=0){var bump=sm(0,.14,rl)*(1-sm(.88,1,rl));roll=-.45*bump;gpx=-.28*bump;}
    sp2.getWorldPosition(Sp);
    eu.set(gp+gpx,psi,roll,'YXZ');qG.setFromEuler(eu);
    var rx=lerp(.14,.09,ak),ry=lerp(-.2,-.03,ak),rz=lerp(-.2,-.25,ak);
    if(mel){rx=.2;ry=-.3;rz=-.25;
      if(sw>=0){if(sw<.3){var a=sw/.3;rx=lerp(.2,.3,a);ry=lerp(-.3,.22,a);rz=lerp(-.25,-.1,a);}else{var b=sm(0,1,(sw-.3)/.7);rx=lerp(.3,-.2,b);ry=lerp(.22,-.4,b);rz=lerp(-.1,-.55,b);}}}
    eu.set(0,psi,0,'YXZ');qU.setFromEuler(eu);
    av.getWorldQuaternion(qV);qV.invert();
    Rw.set(rx,ry,rz).applyQuaternion(qU).add(Sp);
    eu.set(gp+gpx,psi,roll,'YXZ');qG.setFromEuler(eu);
    if(mel)Gp.copy(Rw);else Gp.set(0,.08,-.06).applyQuaternion(qG).add(Rw);
    poleR.set(.5,-1,.35).applyAxisAngle(YA,psi);poleL.set(-.5,-1,.35).applyAxisAngle(YA,psi);
    reach(RA,RF,RH,Rw,poleR);
    if(!mel){
      var zf=clamp((o.mz||-.65)*.34,-.26,-.1),L=o.L||1;
      lg(0,-.045,zf*L,Lw);
      mag.visible=false;
      if(rl>=0){
        var Fg=lg(0,-.045,zf,T1).clone(),Mw=lg(0,-.14,.0,T2).clone(),
            Bu=T3.set(-.2,-.34,-.08).applyQuaternion(qU).add(Sp).clone(),Ch=lg(0,.03,.04,pl).clone(),Ch2=lg(0,.03,.14,p0).clone();
        var e=function(x){return sm(0,1,x);};
        if(rl<.15)Lw.lerpVectors(Fg,Mw,e(rl/.15));
        else if(rl<.35)Lw.lerpVectors(Mw,Bu,e((rl-.15)/.2));
        else if(rl<.5){Lw.copy(Bu);Lw.y+=Math.sin((rl-.35)*40)*.008;}
        else if(rl<.68)Lw.lerpVectors(Bu,Mw,e((rl-.5)/.18));
        else if(rl<.76){Lw.copy(Mw);Lw.y+=Math.sin((rl-.68)/.08*Math.PI)*.025;}
        else if(rl<.86)Lw.lerpVectors(Mw,Ch,e((rl-.76)/.1));
        else if(rl<.92)Lw.lerpVectors(Ch,Ch2,e((rl-.86)/.06));
        else if(rl<.96)Lw.lerpVectors(Ch2,Ch,e((rl-.92)/.04));
        else Lw.lerpVectors(Ch,Fg,e((rl-.96)/.04));
        if((rl>.12&&rl<.35)||(rl>.4&&rl<.7)){mag.visible=true;mag.position.copy(Lw);mag.position.y-=.04;av.worldToLocal(mag.position);mag.quaternion.copy(qV).multiply(qG);}
      }
      reach(LA,LF,LH,Lw,poleL);
      if(LI){T1.set(.3,0,-1).applyQuaternion(qG);LH.getWorldPosition(p0);T1.add(p0);aimB(LH,LI,T1,.6);}
    }
    if(RI){T1.set(0,-.1,-1).applyQuaternion(qG);RH.getWorldPosition(p0);T1.add(p0);aimB(RH,RI,T1,.6);}
    // arma acompanha a mão direita
    gn.visible=o.gunVis!==false;
    gn.position.copy(Gp);av.worldToLocal(gn.position);
    gn.quaternion.copy(qV).multiply(qG);
  }};
}
try{init();}catch(e){console.error('CJ',e);}
})();

(function(){
if(!window.THREE||!window.CJ)return;
var OFX=window.OFX={ready:false,cbs:[],onReady:function(f){if(OFX.ready){try{f();}catch(e){}}else OFX.cbs.push(f);}};
var DATA,DB,PK=null;
try{DATA=JSON.parse(document.getElementById('ofdata').textContent);}catch(e){return;}
var OFT=(function(){
var CMAP=[['black','#17181b'],['blk','#17181b'],['white','#ececec'],['wht','#ececec'],['grey','#85888d'],['gray','#85888d'],['gry','#85888d'],['red','#b3201f'],['blue','#2c55a8'],['blu','#2c55a8'],['green','#2f6b3a'],['grn','#2f6b3a'],['yellow','#d8b629'],['yell','#d8b629'],['orange','#e0742a'],['orn','#e0742a'],['pink','#d96aa0'],['brown','#6b4428'],['brn','#6b4428'],['khaki','#a89868'],['biege','#c9b48a'],['beige','#c9b48a'],['camo','#5b6247'],['gang','#2f55a8'],['denim','#4a6b9c'],['gold','#d4a62a'],['silver','#c4c8cc'],['cream','#e4d9bf'],['crm','#e4d9bf'],['purple','#6b3f93']];
var ARMSKIN={tshirt:.34,tshirt2:.34,hawaii:.34,shirta:.34,baskball:.34,sleevt:.30,vest:.22};
var SLOTS=['hair','mask','hat','glasses','neck','torso','legs','shoes','watch'];
function fb(id,slot){var s=id.toLowerCase();for(var i=0;i<CMAP.length;i++)if(s.indexOf(CMAP[i][0])>=0)return CMAP[i][1];
  if(slot==='neck'||slot==='watch')return '#d4a62a';if(slot==='mask'||slot==='glasses')return '#1a1b1e';return '#6e7076';}
function find(D,slot,id){return D.by[slot+':'+String(id).toLowerCase()];}
function resolve(D,st,tn,hairc){
  st=st||{};tn=tn||{};
  var out={parts:[],body:{torso:!st.torso,arms:!st.torso,hands:true,legs:!st.legs,shoes:!st.shoes,feet:false}};
  SLOTS.forEach(function(s){
    if(!st[s])return;var it=find(D,s,st[s]);if(!it)return;var m=D.models[it.m];if(!m)return;
    var p={slot:s,model:it.m,id:it.id,mode:'cut',specs:[],arm:0};
    var tint=tn[s]||it.c||null,tex=(!tint&&it.t&&D.texes[it.t])?it.t:null;
    var flat=tint||fb(it.id,s);
    (m.groups||[{mat:0}]).forEach(function(g){
      if(s==='hair'){var tk=(m.mats&&m.mats[g.mat])||it.t,bl=/blond/i.test(it.id);
        if(tk&&D.texes[tk])p.specs[g.mat]={t:tk,hair:1,hc:bl?null:hairc};
        else p.specs[g.mat]={c:bl?'#c9a65a':(hairc||'#17120f')};}
      else p.specs[g.mat]=tex?{t:tex}:{c:flat};
    });
    if(s==='torso'||s==='legs'||s==='shoes'){if(tex)p.mode='comp';}
    if(s==='torso'&&(tint||!it.t)&&m.a)p.arm=ARMSKIN[it.m]||0;
    if(s==='shoes'&&it.m==='flipflop')out.body.feet=true;
    out.parts.push(p);
  });
  return out;
}
return {resolve:resolve,fb:fb,find:find,SLOTS:SLOTS,ARMSKIN:ARMSKIN};
})();


DB={by:{},models:DATA.models,texes:DATA.texes};
var LIST={};OFT.SLOTS.forEach(function(s){LIST[s]=[];});
DATA.items.forEach(function(it){DB.by[it.s+':'+it.id.toLowerCase()]=it;if(LIST[it.s])LIST[it.s].push(it);});
var TONES=['#4b2e1f','#7a4b30','#9a6a47','#b98a63','#d9a67e'],HCOL=['#17120f','#4a2c17','#8a5a2b','#c9a65a','#b3301f','#e6e6e6','#2c55a8'];
OFX.TONES=TONES;OFX.HCOL=HCOL;OFX.LIST=LIST;OFX.PRESETS=DATA.presets;OFX.SLOTS=OFT.SLOTS;
function hx(h){return /^#[0-9a-f]{6}$/i.test(h);}
OFX.clean=function(o){
  if(!o||typeof o!=='object')return null;
  var r={st:{},tn:{},sk:1,hc:0},st=o.st||{},tn=o.tn||{};
  OFT.SLOTS.forEach(function(s){var id=st[s];if(typeof id!=='string')return;var it=DB.by[s+':'+id.toLowerCase()];if(!it)return;r.st[s]=it.id;if(typeof tn[s]==='string'&&hx(tn[s]))r.tn[s]=tn[s].toLowerCase();});
  var k=+o.sk;r.sk=(k>=0&&k<TONES.length)?(k|0):1;k=+o.hc;r.hc=(k>=0&&k<HCOL.length)?(k|0):0;return r;
};
OFX.any=function(o){return !!(o&&(Object.keys(o.st).length||o.sk!==1||o.hc));};
OFX.random=function(){
  var r={st:{},tn:{},sk:1,hc:Math.random()*HCOL.length|0};
  function pick(s){var l=LIST[s];return l[Math.random()*l.length|0].id;}
  r.st.torso=pick('torso');r.st.legs=pick('legs');r.st.shoes=pick('shoes');
  if(Math.random()<.7)r.st.hair=pick('hair');if(Math.random()<.45)r.st.hat=pick('hat');if(Math.random()<.5)r.st.neck=pick('neck');
  if(Math.random()<.3)r.st.glasses=pick('glasses');if(Math.random()<.2)r.st.mask=pick('mask');if(Math.random()<.4)r.st.watch=pick('watch');
  return OFX.clean(r);
};
// ---------- pacote binário ----------
function b64u8(s){var b=atob(s),n=b.length,u=new Uint8Array(n);for(var i=0;i<n;i++)u[i]=b.charCodeAt(i);return u;}
(function load(){
  try{
    if(typeof DecompressionStream==='undefined'||typeof Response==='undefined')return;
    var u8=b64u8(document.getElementById('ofpack').textContent.replace(/\s+/g,''));
    new Response(new Blob([u8]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer().then(function(ab){
      PK=ab;OFX.ready=true;var l=OFX.cbs;OFX.cbs=[];l.forEach(function(f){try{f();}catch(e){}});
    }).catch(function(e){console.error('OFX pack',e);});
  }catch(e){console.error('OFX',e);}
})();
// ---------- geometria / texturas / materiais (com cache) ----------
var GC={},TXC={},IMC={},MC={};
function geoRaw(name){
  if(GC[name])return GC[name];
  var m=DB.models[name],nv=m.nv,p16=new Uint16Array(PK,m.p,nv*3),n8=new Int8Array(PK,m.n,nv*3),u16=new Uint16Array(PK,m.u,nv*2),
      jn=new Uint8Array(PK,m.j,nv*4),w8=new Uint8Array(PK,m.w,nv*4),ix=new Uint16Array(PK,m.i,m.ni);
  var pos=new Float32Array(nv*3),nor=new Float32Array(nv*3),uv=new Float32Array(nv*2),wg=new Float32Array(nv*4),sj=new Uint16Array(nv*4),k,v;
  for(v=0;v<nv;v++){
    for(k=0;k<3;k++){pos[v*3+k]=m.lo[k]+p16[v*3+k]/65535*m.sc[k];nor[v*3+k]=n8[v*3+k]/127;}
    for(k=0;k<2;k++)uv[v*2+k]=m.ulo[k]+u16[v*2+k]/65535*m.usc[k];
    for(k=0;k<4;k++){wg[v*4+k]=w8[v*4+k]/255;sj[v*4+k]=jn[v*4+k];}
  }
  var g=new THREE.BufferGeometry();
  g.setAttribute('position',new THREE.BufferAttribute(pos,3));g.setAttribute('normal',new THREE.BufferAttribute(nor,3));g.setAttribute('uv',new THREE.BufferAttribute(uv,2));
  g.setAttribute('skinIndex',new THREE.BufferAttribute(sj,4));g.setAttribute('skinWeight',new THREE.BufferAttribute(wg,4));
  if(m.a){var a8=new Uint8Array(PK,m.a,nv),af=new Float32Array(nv);for(v=0;v<nv;v++)af[v]=a8[v]/255;g.setAttribute('armw',new THREE.BufferAttribute(af,1));}
  g.setIndex(new THREE.BufferAttribute(new Uint16Array(ix),1));
  if(m.groups.length>1)m.groups.forEach(function(gr){g.addGroup(gr.off,gr.n,gr.mat);});
  return GC[name]=g;
}
// remove triângulos (mantém atributos/skin); grupos de material preservados
function clipGeo(g,keep){
  var pos=g.attributes.position.array,ix=g.index.array,out=[],gl=[],gs=(g.groups&&g.groups.length)?g.groups:[{start:0,count:ix.length,materialIndex:0}];
  gs.forEach(function(gr){
    var s0=out.length,t,a,b,c;
    for(t=gr.start;t<gr.start+gr.count;t+=3){
      a=ix[t];b=ix[t+1];c=ix[t+2];
      if(keep((pos[a*3]+pos[b*3]+pos[c*3])/3,(pos[a*3+1]+pos[b*3+1]+pos[c*3+1])/3,(pos[a*3+2]+pos[b*3+2]+pos[c*3+2])/3))out.push(a,b,c);
    }
    if(out.length>s0)gl.push([s0,out.length-s0,gr.materialIndex]);
  });
  var ng=new THREE.BufferGeometry(),n;
  for(n in g.attributes)ng.setAttribute(n,g.attributes[n]);
  ng.setIndex(new THREE.BufferAttribute(new Uint16Array(out),1));
  if(g.groups&&g.groups.length>1)gl.forEach(function(q){ng.addGroup(q[0],q[1],q[2]);});
  return ng;
}
function geo(name,slot){
  var k=name+'|'+((slot==='hair'||slot==='torso')?slot:'');
  if(GC[k])return GC[k];
  var g=geoRaw(name);
  // cabelo: a franja nunca cobre olhos/nariz/boca (frente do rosto, abaixo da sobrancelha)
  if(slot==='hair')g=clipGeo(g,function(x,y,z){return !(z>2.8&&y<67.6&&Math.abs(x)<3.7);});
  // roupa de cima: capuz/gola altos não cobrem a cabeça nem o rosto
  else if(slot==='torso')g=clipGeo(g,function(x,y,z){return y<=65.9;});
  return GC[k]=g;
}
function imgFor(key){
  if(IMC[key])return IMC[key];
  return IMC[key]=new Promise(function(res){var im=new Image();im.onload=function(){res(im);};im.onerror=function(){res(null);};im.src='data:image/webp;base64,'+DB.texes[key].d;});
}
function hairRecolor(im,hex){
  var w=im.width,h=im.height,cv=document.createElement('canvas');cv.width=w;cv.height=h;
  var x=cv.getContext('2d');x.drawImage(im,0,0);
  var id=x.getImageData(0,0,w,h),d=id.data,c=[parseInt(hex.substr(1,2),16),parseInt(hex.substr(3,2),16),parseInt(hex.substr(5,2),16)],px,py,i,l,f;
  for(py=0;py<h;py++)for(px=0;px<w;px++){
    if(px>w*.58&&py>h*.3)continue;           // rosto (sobrancelha, olho, boca, dentes) fica como está
    i=(py*w+px)*4;l=d[i]*.3+d[i+1]*.59+d[i+2]*.11;
    if(l>70)continue;                          // só os pixels escuros (fios)
    f=Math.max(.45,Math.min(2.2,l/26));
    d[i]=Math.min(255,c[0]*f);d[i+1]=Math.min(255,c[1]*f);d[i+2]=Math.min(255,c[2]*f);
  }
  x.putImageData(id,0,0);return cv;
}
function texFor(key,comp,skin,hcol){
  var id=key+'|'+(comp?skin:'')+'|'+(hcol||'');if(TXC[id])return TXC[id];
  var t=new THREE.Texture();t.flipY=false;t.wrapS=t.wrapT=THREE.RepeatWrapping;t.anisotropy=4;
  var e={t:t,p:imgFor(key).then(function(im){
    if(!im)return;var src=im;
    if(comp){var cv=document.createElement('canvas');cv.width=im.width;cv.height=im.height;var x=cv.getContext('2d');x.fillStyle=skin;x.fillRect(0,0,cv.width,cv.height);x.drawImage(im,0,0);src=cv;}
    if(!comp&&hcol)src=hairRecolor(im,hcol);
    t.image=src;t.needsUpdate=true;
  })};
  return TXC[id]=e;
}
function mkMat(p,gi,skin,jobs){
  var sp=p.specs[gi]||{c:'#6e7076'},comp=p.mode==='comp'&&sp.t&&DB.texes[sp.t].a;
  var hcol=(sp.t&&sp.hair&&sp.hc&&String(sp.hc).toLowerCase()!=='#17120f')?String(sp.hc).toLowerCase():'';
  var key=[p.mode,sp.t||sp.c,comp?skin:'',p.arm?skin:'',hcol].join('|');
  if(sp.t){var te=texFor(sp.t,!!comp,skin,hcol);jobs.push(te.p);}
  if(MC[key])return MC[key];
  var o={skinning:true,side:THREE.DoubleSide};
  if(sp.t){o.map=texFor(sp.t,!!comp,skin,hcol).t;o.color=0xdddddd;if(p.mode==='cut')o.alphaTest=.5;}
  else o.color=new THREE.Color(sp.c);
  var mt=new THREE.MeshLambertMaterial(o);
  if(p.arm){
    var sc=new THREE.Color(skin);
    mt.onBeforeCompile=function(sh){
      sh.uniforms.uSkinC={value:sc};
      sh.vertexShader='attribute float armw;varying float vArmW;\n'+sh.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nvArmW=armw;');
      sh.fragmentShader='varying float vArmW;uniform vec3 uSkinC;\n'+sh.fragmentShader.replace('#include <color_fragment>','#include <color_fragment>\ndiffuseColor.rgb=mix(diffuseColor.rgb,uSkinC,vArmW);');
    };
    mt.customProgramCacheKey=function(){return 'armw';};
  }
  return MC[key]=mt;
}
// ---------- tom de pele (cabeça/mãos) ----------
var TT={};
function tintTex(tx,tone){
  var k=tx.uuid+'|'+tone;if(TT[k])return TT[k];
  var im=tx.image,w=im.width,h=im.height,cv=document.createElement('canvas');cv.width=w;cv.height=h;
  var x=cv.getContext('2d');x.drawImage(im,0,0);
  var id=x.getImageData(0,0,w,h),d=id.data,a=new THREE.Color(TONES[tone]),b=new THREE.Color(TONES[1]),i,
      r0=Math.min(2.2,a.r/Math.max(b.r,.02)),g0=Math.min(2.2,a.g/Math.max(b.g,.02)),b0=Math.min(2.2,a.b/Math.max(b.b,.02));
  for(i=0;i<d.length;i+=4){d[i]=Math.min(255,d[i]*r0);d[i+1]=Math.min(255,d[i+1]*g0);d[i+2]=Math.min(255,d[i+2]*b0);}
  x.putImageData(id,0,0);
  var t=new THREE.CanvasTexture(cv);t.flipY=false;t.wrapS=t.wrapT=THREE.RepeatWrapping;t.anisotropy=tx.anisotropy||1;
  return TT[k]=t;
}
var TM={};
function toneMat(base,tone){
  if(tone===1)return base;
  var k=base.uuid+'|'+tone;if(TM[k])return TM[k];
  var m=base.clone();
  if(base.map&&base.map.image&&base.map.image.width)m.map=tintTex(base.map,tone);
  else{var a=new THREE.Color(TONES[tone]),b=new THREE.Color(TONES[1]),f=function(x,y){return Math.min(1.6,x/Math.max(y,.02));};
    m.color.setRGB(base.color.r*f(a.r,b.r),base.color.g*f(a.g,b.g),base.color.b*f(a.b,b.b));}
  m.needsUpdate=true;
  return TM[k]=m;
}
// ---------- vestir ----------
CJ.dress=function(R,o){
  if(!R||!R.bm)return;
  var tok=R._tok=(R._tok||0)+1,bm=R.bm,i;
  (R.cl||[]).forEach(function(m){R.mod.remove(m);});R.cl=[];
  if(!R._base)R._base={head:bm.head.material,body:bm.torso.material};
  var ol=OFX.clean(o),tone=ol?ol.sk:1;
  var tmb=toneMat(R._base.body,tone);bm.torso.material=tmb;if(bm.arms)bm.arms.material=tmb;if(bm.hands)bm.hands.material=tmb;bm.head.material=toneMat(R._base.head,tone);
  ['torso','arms','hands','head','shoes','legs'].forEach(function(n){if(bm[n])bm[n].visible=true;});
  if(!ol||!OFX.ready||!OFX.any(ol))return;
  var skin=TONES[tone],res=OFT.resolve(DB,ol.st,ol.tn,HCOL[ol.hc]),jobs=[],made=[];
  bm.torso.visible=res.body.torso;bm.arms.visible=res.body.arms;bm.legs.visible=res.body.legs;bm.shoes.visible=res.body.shoes;
  function add(name,p){
    var g=geo(name,p.slot),mt,gl=DB.models[name].groups;
    if(gl.length>1){var arr=[];gl.forEach(function(gr){arr[gr.mat]=mkMat(p,gr.mat,skin,jobs);});mt=arr;}
    else{mt=mkMat(p,gl[0].mat,skin,jobs);}
    var m=new THREE.SkinnedMesh(g,mt);m.frustumCulled=false;m.castShadow=true;m.visible=false;
    R.mod.add(m);m.updateMatrixWorld(true);m.bind(R.sk,new THREE.Matrix4());R.cl.push(m);made.push(m);
  }
  if(res.body.feet)add('feet',{mode:'cut',specs:[{c:skin},{c:skin},{c:skin},{c:skin}],arm:0});
  res.parts.forEach(function(p){add(p.model,p);});
  Promise.all(jobs).then(function(){if(R._tok!==tok)return;made.forEach(function(m){m.visible=true;});});
};
})();


function sfInflate(src,outLen){
  var out=new Uint8Array(outLen),op=0,ip=2,bb=0,bc=0;
  function bits(n){while(bc<n){bb|=src[ip++]<<bc;bc+=8;}var v=bb&((1<<n)-1);bb>>>=n;bc-=n;return v;}
  function build(lens,n){var cnt=new Uint16Array(16),off=new Uint16Array(16),sym=new Uint16Array(n),i;
    for(i=0;i<n;i++)cnt[lens[i]]++;cnt[0]=0;
    for(i=1;i<16;i++)off[i]=off[i-1]+cnt[i-1];
    for(i=0;i<n;i++)if(lens[i])sym[off[lens[i]]++]=i;
    return {c:cnt,s:sym};}
  function dec(h){var code=0,first=0,index=0;
    for(var l=1;l<16;l++){code|=bits(1);var c=h.c[l];if(code-c<first)return h.s[index+(code-first)];index+=c;first+=c;first<<=1;code<<=1;}
    return -1;}
  var LB=[3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258],
      LE=[0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0],
      DB=[1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577],
      DE=[0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13];
  var fixL=null,fixD=null;
  function fixed(){if(fixL)return;var l=new Uint8Array(288),i;for(i=0;i<144;i++)l[i]=8;for(;i<256;i++)l[i]=9;for(;i<280;i++)l[i]=7;for(;i<288;i++)l[i]=8;fixL=build(l,288);
    var d=new Uint8Array(30);for(i=0;i<30;i++)d[i]=5;fixD=build(d,30);}
  var last;
  do{
    last=bits(1);var t=bits(2);
    if(t===0){bb=0;bc=0;var len=src[ip]|(src[ip+1]<<8);ip+=4;for(var q=0;q<len;q++)out[op++]=src[ip++];}
    else{
      var hl,hd;
      if(t===1){fixed();hl=fixL;hd=fixD;}
      else{
        var nl=bits(5)+257,nd=bits(5)+1,nc=bits(4)+4,ord=[16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15],cl=new Uint8Array(19),i;
        for(i=0;i<nc;i++)cl[ord[i]]=bits(3);
        var ch=build(cl,19),lens=new Uint8Array(nl+nd);i=0;
        while(i<nl+nd){var s=dec(ch);
          if(s<16)lens[i++]=s;
          else{var pv=0,rp;if(s===16){pv=lens[i-1];rp=3+bits(2);}else if(s===17)rp=3+bits(3);else rp=11+bits(7);while(rp--)lens[i++]=pv;}}
        hl=build(lens.subarray(0,nl),nl);hd=build(lens.subarray(nl),nd);
      }
      for(;;){
        var sy=dec(hl);
        if(sy<256)out[op++]=sy;
        else if(sy===256)break;
        else{sy-=257;var ln=LB[sy]+bits(LE[sy]),ds=dec(hd),dist=DB[ds]+bits(DE[ds]);
          for(var k=0;k<ln;k++){out[op]=out[op-dist];op++;}}
      }
    }
  }while(!last);
  return out;
}



(function(){
var cash=500,nearGun=false,sky=0x7cc8ff,MPX={},botsOn=true,inMenu=true,paused=false,DYN=1;
var DIFI=0,DIFM=[1,1.4,2];
var ST=(function(){var d={pr:0,sh:-1,fog:0,part:1,sens:1,sensA:.7,fov:72,auto:0,vsfx:1,vamb:.5,tod:0},s={};try{s=JSON.parse(localStorage.getItem('m3dset')||'{}');}catch(e){}for(var k in d)if(typeof s[k]==='number')d[k]=s[k];return d;})();
var scene=new THREE.Scene();
scene.background=new THREE.Color(sky);
scene.fog=new THREE.Fog(sky,18,85);
var cam=new THREE.PerspectiveCamera(72,innerWidth/innerHeight,0.1,200);
var R=new THREE.WebGLRenderer({antialias:true});
R.setPixelRatio(Math.min(devicePixelRatio||1,2));
R.setSize(innerWidth,innerHeight);
document.body.appendChild(R.domElement);R.domElement.style.filter='saturate(1.28) contrast(1.05)';R.shadowMap.type=THREE.PCFSoftShadowMap;R.shadowMap.autoUpdate=false;R.toneMapping=THREE.ACESFilmicToneMapping;R.toneMappingExposure=1.3;

var hemi=new THREE.HemisphereLight(0xcfe9ff,0x3fae3a,0.95);scene.add(hemi);
var SUNO=new THREE.Vector3(30,50,20),sun=new THREE.DirectionalLight(0xffe0a0,1.0);
sun.position.copy(SUNO);scene.add(sun);scene.add(sun.target);
sun.shadow.camera.left=-30;sun.shadow.camera.right=30;sun.shadow.camera.top=30;sun.shadow.camera.bottom=-30;sun.shadow.camera.near=5;sun.shadow.camera.far=140;sun.shadow.bias=-0.0006;sun.shadow.normalBias=.05;
// céu em degradê + sol
var skyG=new THREE.SphereGeometry(160,24,14),skyC=new Float32Array(skyG.attributes.position.count*3),cH=new THREE.Color(sky),cT=new THREE.Color(0x1f6fe0),cX=new THREE.Color();
for(var si=0;si<skyG.attributes.position.count;si++){cX.copy(cH).lerp(cT,Math.pow(Math.max(0,skyG.attributes.position.getY(si)/160),.6));skyC[si*3]=cX.r;skyC[si*3+1]=cX.g;skyC[si*3+2]=cX.b;}
skyG.setAttribute('color',new THREE.BufferAttribute(skyC,3));
var skyD=new THREE.Mesh(skyG,new THREE.MeshBasicMaterial({vertexColors:true,side:THREE.BackSide,fog:false,depthWrite:false}));skyD.renderOrder=-10;skyD.frustumCulled=false;scene.add(skyD);
var sunD=new THREE.Mesh(new THREE.CircleGeometry(9,24),new THREE.MeshBasicMaterial({color:0xfff6d0,fog:false,depthWrite:false}));
var sunH=new THREE.Mesh(new THREE.CircleGeometry(24,24),new THREE.MeshBasicMaterial({color:0xfff2b0,fog:false,depthWrite:false,transparent:true,opacity:.25,blending:THREE.AdditiveBlending}));
[sunD,sunH].forEach(function(o,i){o.position.copy(SUNO).normalize().multiplyScalar(150);o.lookAt(0,0,0);o.renderOrder=-9+i;o.frustumCulled=false;skyD.add(o);});

function mat(c){return new THREE.MeshLambertMaterial({color:c});}
function mkTex(kind,rep_){
  var c=document.createElement('canvas');c.width=c.height=128;var g=c.getContext('2d'),i,x,y;
  function noise(base,amp){g.fillStyle=base;g.fillRect(0,0,128,128);for(i=0;i<1400;i++){var v=Math.random()*amp;g.fillStyle='rgba('+(Math.random()<.5?'0,0,0':'255,255,255')+','+(v/255)+')';g.fillRect(Math.random()*128,Math.random()*128,2,2);}}
  if(kind==='brick'){g.fillStyle='#8d8d8d';g.fillRect(0,0,128,128);for(y=0;y<8;y++)for(x=0;x<4;x++){var o=(y%2)*16,s=185+Math.random()*60|0;g.fillStyle='rgb('+s+','+s+','+s+')';g.fillRect(x*32+o+1,y*16+1,30,14);}}
  else if(kind==='asphalt'){noise('#3b3c40',60);g.fillStyle='rgba(0,0,0,.35)';g.fillRect(20,0,1,128);g.strokeStyle='rgba(0,0,0,.4)';g.beginPath();g.moveTo(90,0);g.lineTo(80,60);g.lineTo(95,128);g.stroke();g.fillStyle='#d8b92a';g.fillRect(62,0,4,64);}
  else if(kind==='concrete'){noise('#a9a9a4',50);g.fillStyle='rgba(0,0,0,.25)';g.fillRect(0,63,128,2);g.fillRect(63,0,2,128);}
  else if(kind==='wood'){g.fillStyle='#b58a5a';g.fillRect(0,0,128,128);for(y=0;y<8;y++){var s2=150+Math.random()*50|0;g.fillStyle='rgb('+s2+','+(s2*.75|0)+','+(s2*.5|0)+')';g.fillRect(0,y*16+1,128,14);}}
  else{noise('#f0f0f0',70);}
  var t=new THREE.CanvasTexture(c);t.wrapS=t.wrapT=THREE.RepeatWrapping;if(rep_)t.repeat.set(rep_,rep_);t.anisotropy=4;return t;
}
var TXB=mkTex('brick'),TXC=mkTex('concrete'),TXW=mkTex('wood'),TXA=mkTex('asphalt'),TXG=mkTex('grass',55);
var woodM=new THREE.MeshLambertMaterial({map:TXW,color:0x9a7a55}),concM=new THREE.MeshLambertMaterial({map:TXC,color:0xfff0d2}),walkM=new THREE.MeshLambertMaterial({map:TXC,color:0xffe8c4}),asphM=new THREE.MeshLambertMaterial({map:TXA,polygonOffset:true,polygonOffsetFactor:-2,polygonOffsetUnits:-2});

function cvs(w,h){var c=document.createElement('canvas');c.width=w;c.height=h;return [c,c.getContext('2d')];}
function spk(g,w,h,n,a){for(var i=0;i<n;i++){g.fillStyle='rgba('+(Math.random()<.5?'0,0,0':'255,255,255')+','+Math.random()*a+')';g.fillRect(Math.random()*w,Math.random()*h,1+Math.random()*2,1+Math.random()*2);}}
function tx2(c,rx,ry){var t=new THREE.CanvasTexture(c);t.wrapS=t.wrapT=THREE.RepeatWrapping;if(rx)t.repeat.set(rx,ry||rx);t.anisotropy=4;return t;}
(function(){
 var k=cvs(256,256),g=k[1],i;g.fillStyle='#34353a';g.fillRect(0,0,256,256);spk(g,256,256,5000,.22);
 for(i=0;i<6;i++){g.fillStyle='rgba(0,0,0,'+(.1+Math.random()*.12)+')';g.fillRect(Math.random()*200,Math.random()*230,20+Math.random()*50,12+Math.random()*30);}
 g.fillStyle='rgba(0,0,0,.25)';g.fillRect(70,0,10,256);g.fillRect(176,0,10,256);
 g.strokeStyle='rgba(0,0,0,.45)';g.lineWidth=1.2;for(i=0;i<4;i++){g.beginPath();var cx=Math.random()*256,cy=Math.random()*256;g.moveTo(cx,cy);for(var j=0;j<5;j++){cx+=Math.random()*24-12;cy+=Math.random()*24;g.lineTo(cx,cy);}g.stroke();}
 g.fillStyle='#e9e9e0';g.fillRect(8,0,5,256);g.fillRect(243,0,5,256);
 g.fillStyle='#e0b81e';g.fillRect(122,0,4,150);g.fillRect(130,0,4,150);g.fillRect(122,190,4,40);g.fillRect(130,190,4,40);
 asphM.map=tx2(k[0]);
 k=cvs(128,128);g=k[1];g.fillStyle='#b9b8b0';g.fillRect(0,0,128,128);spk(g,128,128,1500,.2);g.fillStyle='rgba(60,60,55,.55)';for(i=0;i<=128;i+=32){g.fillRect(i,0,2,128);g.fillRect(0,i,128,2);}
 g.fillStyle='rgba(0,0,0,.2)';g.fillRect(0,0,128,5);walkM.map=tx2(k[0]);
 k=cvs(128,128);g=k[1];g.fillStyle='#eee9de';g.fillRect(0,0,128,128);spk(g,128,128,2500,.14);
 for(i=0;i<14;i++){g.fillStyle='rgba(70,60,45,'+Math.random()*.1+')';g.fillRect(Math.random()*128,0,2+Math.random()*5,40+Math.random()*88);}
 g.strokeStyle='rgba(60,50,40,.3)';g.beginPath();g.moveTo(90,10);g.lineTo(84,40);g.lineTo(93,70);g.stroke();TXP=tx2(k[0]);
 k=cvs(128,128);g=k[1];g.fillStyle='#5a2a20';g.fillRect(0,0,128,128);
 for(var y=0;y<8;y++)for(var x=0;x<9;x++){var ox=(y%2)*8,sh=170+Math.random()*60|0;g.fillStyle='rgb('+sh+','+(sh*.62|0)+','+(sh*.5|0)+')';g.beginPath();g.arc(x*16+ox,y*16+10,8.5,0,Math.PI);g.lineTo(x*16+ox-8.5,y*16-2);g.lineTo(x*16+ox+8.5,y*16-2);g.fill();}
 spk(g,128,128,900,.18);TXR=tx2(k[0],5,2);
})();
var TXP,TXR,WT=0;
function brickM(col){return new THREE.MeshLambertMaterial({map:TXB,color:col});}
function texBox(w,h,d,m){var g=new THREE.BoxGeometry(w,h,d);if(m&&m.map){var uv=g.attributes.uv,S=2.2,sc=[[d,h],[d,h],[w,d],[w,d],[w,h],[w,h]];for(var f=0;f<6;f++)for(var v=0;v<4;v++){var i=f*4+v;uv.setXY(i,uv.getX(i)*sc[f][0]/S,uv.getY(i)*sc[f][1]/S);}}return g;}
var FL=[];
function floorH(x,z,cur){var best=null;for(var i=0;i<FL.length;i++){var f=FL[i];if(x<f.x0||x>f.x1||z<f.z0||z>f.z1)continue;var h=f.h;if(f.r){var u=(f.r>0?(z-f.z0):(f.z1-z))/(f.z1-f.z0);h=f.h0+(f.h1-f.h0)*Math.max(0,Math.min(1,u));}if(h<=cur+.65&&(best===null||h>best))best=h;}return best===null?gh(x,z):best;}
var seed=7;
function rnd(){seed|=0;seed=seed+0x6D2B79F5|0;var t=Math.imul(seed^seed>>>15,1|seed);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296;}

// === MAPA: SÃO FRANCISCO (mapa do Car Driving Simulator SF, escala 0,55) ===
var pads=[],ROADS=[],RW=4.2,HS=[],TW=[];
var SF=(function(){
  var el=document.getElementById('sfmap'),b64=el.textContent.replace(/\s+/g,''),bin=atob(b64),nb=bin.length,zz=new Uint8Array(nb),i,j;
  for(i=0;i<nb;i++)zz[i]=bin.charCodeAt(i);
  bin='';
  var raw=sfInflate(zz,+el.getAttribute('data-n'));zz=null;
  var dv=new DataView(raw.buffer),ml=dv.getUint32(0,true),M=JSON.parse(new TextDecoder().decode(raw.subarray(4,4+ml))),off={},p=(4+ml+3)&~3;
  M.secs.forEach(function(q){off[q[0]]={o:p,n:q[1]};p+=(q[1]+3)&~3;});
  var HX0=M.HX0,HZ0=M.HZ0,HW=M.HW,HH=M.HH,X0=-216,X1=216,Z0=-312,Z1=312;
  // altura do terreno (1 m, delta por linha, 1/32 m)
  var Hd=new Int16Array(raw.buffer,off.H.o,HW*HH),H=new Float32Array(HW*HH),acc;
  for(j=0;j<HH;j++){acc=0;for(i=0;i<HW;i++){acc+=Hd[j*HW+i];H[j*HW+i]=acc/32;}}
  var F=new Uint8Array(raw.buffer,off.F.o,HW*HH);
  function gh0(x,z){
    var fx=x-HX0-.5,fz=z-HZ0-.5,ix=Math.floor(fx),iz=Math.floor(fz);
    if(ix<0)ix=0;else if(ix>HW-2)ix=HW-2;if(iz<0)iz=0;else if(iz>HH-2)iz=HH-2;
    var tx=fx-ix,tz=fz-iz;if(tx<0)tx=0;else if(tx>1)tx=1;if(tz<0)tz=0;else if(tz>1)tz=1;
    var k=iz*HW+ix;return (H[k]*(1-tx)+H[k+1]*tx)*(1-tz)+(H[k+HW]*(1-tx)+H[k+HW+1]*tx)*tz;
  }
  function fl(x,z){var ix=Math.floor(x-HX0),iz=Math.floor(z-HZ0);if(ix<0||iz<0||ix>=HW||iz>=HH)return 0;return F[iz*HW+ix];}
  var SFo={M:M,gh:gh0,X0:X0,X1:X1,Z0:Z0,Z1:Z1,poi:M.poi,tiles:[],boxes:null};
  SFo.inside=function(x,z){return (fl(x,z)&8)!==0;};
  SFo.road=function(x,z){return (fl(x,z)&2)!==0;};
  SFo.det=true;SFo.rp=function(){var R=SFo.det?rnd:Math.random;for(var t=0;t<200;t++){var x=X0+R()*(X1-X0),z=Z0+R()*(Z1-Z0);if(fl(x,z)&8)return {x:x,z:z};}return {x:M.poi.house.x+8,z:M.poi.house.z};};
  SFo.clamp=function(o){if(o.x<X0+1)o.x=X0+1;else if(o.x>X1-1)o.x=X1-1;if(o.z<Z0+1)o.z=Z0+1;else if(o.z>Z1-1)o.z=Z1-1;};
  // caixas de colisão
  var nb2=M.nbox,Bq=new Int32Array(raw.buffer,off.B.o,nb2*6),bx=[];
  for(i=0;i<nb2;i++){var q=i*6;bx.push([Bq[q]/32,Bq[q+1]/32,Bq[q+2]/32,Bq[q+3]/32,Bq[q+4]/32,Bq[q+5]/32]);}
  SFo.boxes=bx;
  // ---- materiais/texturas ----
  var MT={};
  function matFor(t,al){
    var k=t+'_'+al;if(MT[k])return MT[k];var m;
    if(t<0)m=new THREE.MeshLambertMaterial({color:0xbdbdbd,side:THREE.DoubleSide});
    else{
      var tex=new THREE.Texture();tex.wrapS=tex.wrapT=THREE.RepeatWrapping;tex.flipY=false;tex.anisotropy=4;
      var ti=M.tex[String(t)],s=off['tex'+t],blob=new Blob([raw.slice(s.o,s.o+s.n)],{type:ti[0]==='png'?'image/png':'image/jpeg'}),url=URL.createObjectURL(blob),im=new Image();
      im.onload=function(){tex.image=im;tex.needsUpdate=true;URL.revokeObjectURL(url);};im.src=url;
      m=new THREE.MeshLambertMaterial({map:tex,side:THREE.DoubleSide,transparent:!!al,alphaTest:al?.45:0});
    }
    return MT[k]=m;
  }
  // ---- geometria por tile ----
  var go=off.geo.o;
  M.tiles.forEach(function(T){
    var nv=T.nv,q=new Int16Array(raw.buffer,go+T.op,nv*3),nn=new Int8Array(raw.buffer,go+T.on,nv*4),P=new Float32Array(nv*3),N=new Float32Array(nv*3),k;
    for(k=0;k<nv;k++){P[k*3]=T.ox+q[k*3]/64;P[k*3+1]=q[k*3+1]/64;P[k*3+2]=T.oz+q[k*3+2]/64;N[k*3]=nn[k*4]/127;N[k*3+1]=nn[k*4+1]/127;N[k*3+2]=nn[k*4+2]/127;}
    var g=new THREE.BufferGeometry();
    g.setAttribute('position',new THREE.BufferAttribute(P,3));g.setAttribute('normal',new THREE.BufferAttribute(N,3));
    g.setAttribute('uv',new THREE.BufferAttribute(new Float32Array(raw.buffer,go+T.ou,nv*2),2));
    g.setIndex(new THREE.BufferAttribute(new Uint16Array(raw.buffer,go+T.oi,T.ni),1));
    g.computeBoundingSphere();
    var me=new THREE.Mesh(g,matFor(T.t,T.al));me.userData.sh=1;me.userData.nomerge=1;me.receiveShadow=true;scene.add(me);
    var bs=g.boundingSphere;SFo.tiles.push({m:me,x:bs.center.x,y:bs.center.y,z:bs.center.z,r:bs.radius});
  });
  // ---- terreno ao redor (e sob a cidade) ----
  var SG_=4,gw=Math.floor(HW/SG_),gh_=Math.floor(HH/SG_);
  var gg_=new THREE.PlaneGeometry(gw*SG_,gh_*SG_,gw,gh_);gg_.rotateX(-Math.PI/2);
  var gp=gg_.attributes.position,gc=new Float32Array(gp.count*3),cx0=HX0+gw*SG_/2,cz0=HZ0+gh_*SG_/2;
  for(i=0;i<gp.count;i++){
    var x=gp.getX(i)+cx0,z=gp.getZ(i)+cz0,y=gh0(x,z)-.12,ed=Math.min(x-HX0,HX0+gw*SG_-x,z-HZ0,HZ0+gh_*SG_-z);
    if(ed<16)y-=(16-ed)*.5;
    gp.setXYZ(i,x,y,z);
    var n_=Math.sin(x*.21)*Math.cos(z*.17)*.05,hh=Math.max(0,Math.min(1,(y-4)/26));
    gc[i*3]=.34+.22*hh+n_;gc[i*3+1]=.56-.12*hh+n_;gc[i*3+2]=.26+.02*hh+n_;
  }
  gg_.setAttribute('color',new THREE.BufferAttribute(gc,3));gg_.computeVertexNormals();
  SFo.gg=gg_;SFo.ground=new THREE.Mesh(gg_,new THREE.MeshLambertMaterial({vertexColors:true}));
  var far=new THREE.Mesh(new THREE.PlaneGeometry(3000,3000),new THREE.MeshLambertMaterial({color:0x5b8f3f}));far.rotation.x=-Math.PI/2;far.position.set(0,-9,0);far.userData.sh=1;far.userData.nomerge=1;scene.add(far);
  // ---- mapa do radar (1 px = 1 m) ----
  var mc=document.createElement('canvas');mc.width=432;mc.height=624;var mx=mc.getContext('2d');
  mx.fillStyle='#6cb25a';mx.fillRect(0,0,432,624);
  var id=mx.createImageData(432,624),dd=id.data;
  for(j=0;j<624;j++)for(i=0;i<432;i++){var f=F[(j+(-312-HZ0))*HW+(i+(-216-HX0))],o4=(j*432+i)*4,r,g2,b2;
    if(!(f&1)){r=70;g2=95;b2=60;}else if(f&2){r=160;g2=160;b2=156;}else if(f&4){r=222;g2=218;b2=204;}else{r=108;g2=178;b2=90;}
    dd[o4]=r;dd[o4+1]=g2;dd[o4+2]=b2;dd[o4+3]=255;}
  mx.putImageData(id,0,0);
  mx.fillStyle='#8a8f9c';
  bx.forEach(function(b){if(b[5]-b[4]>2.5&&b[4]>-50)mx.fillRect(b[0]-b[2]-216,b[1]-b[3]-312,b[2]*2,b[3]*2);});
  SFo.mm=mc;
  return SFo;
})();
var gg=SF.gg;scene.add(SF.ground);
var STA={x:SF.poi.house.x,z:SF.poi.house.z,y:SF.poi.house.y};
function gh(x,z){return SF.gh(x,z);}
function inSta(x,z){return Math.abs(x-STA.x)<12&&Math.abs(z-STA.z)<14;}

var HS=[],TW=[],WPK=['shot','smg','snip','pist','lmg','rev','dmr','ak'],CB=[0xffc93c,0xff6b4a,0x3fb8ff,0x4cd964,0xff6fb5,0xb56bff,0xfff0d0,0xff9a2e,0x2de0c0,0xff4d5e],RC=[0xff6b3a,0x3a7bff,0x2fc94a,0xffc21a,0xa55bff,0xe8262a,0x30c0d8,0xff3d9a],RCi=0;

// === COLISORES (círculos e caixas) ===
var colliders=[];
function addC(x,z,r,h){var k={x:x,z:z,r:r,b:-50,t:gh(x,z)+h};colliders.push(k);return k;}
function addB(x,z,hx,hz,yb,yt,nc){var k={x:x,z:z,hx:hx,hz:hz,r:Math.hypot(hx,hz),b:yb,t:yt,hi:yb-gh(x,z)>1.8,nc:nc};colliders.push(k);return k;}
function bx3(x,z,hx,hz,yb,yt,m,nc){var me=new THREE.Mesh(texBox(hx*2,yt-yb,hz*2,m),m);me.position.set(x,(yb+yt)/2,z);scene.add(me);return addB(x,z,hx,hz,yb,yt,nc);}
function dk(k,x,z){if(k.hx===undefined)return Math.hypot(x-k.x,z-k.z)-k.r;var dx=Math.max(Math.abs(x-k.x)-k.hx,0),dz=Math.max(Math.abs(z-k.z)-k.hz,0);return Math.hypot(dx,dz);}
function pushK(k,o,m){
  if(k.hx===undefined){var cx=o.x-k.x,cz=o.z-k.z,d=Math.hypot(cx,cz);if(d<k.r+m&&d>0){o.x=k.x+cx/d*(k.r+m);o.z=k.z+cz/d*(k.r+m);}return;}
  var qx=Math.max(k.x-k.hx,Math.min(o.x,k.x+k.hx)),qz=Math.max(k.z-k.hz,Math.min(o.z,k.z+k.hz)),dx=o.x-qx,dz=o.z-qz,d2=Math.hypot(dx,dz);
  if(d2<m){if(d2>1e-4){o.x=qx+dx/d2*m;o.z=qz+dz/d2*m;}else{var ex=k.hx-Math.abs(o.x-k.x),ez=k.hz-Math.abs(o.z-k.z);if(ex<ez)o.x=k.x+(o.x>=k.x?1:-1)*(k.hx+m);else o.z=k.z+(o.z>=k.z?1:-1)*(k.hz+m);}}
}
function hitK(k,p){return p.y>=k.b&&p.y<=k.t&&(k.hx===undefined?Math.hypot(p.x-k.x,p.z-k.z)<k.r*.7:(Math.abs(p.x-k.x)<k.hx&&Math.abs(p.z-k.z)<k.hz));}
SF.boxes.forEach(function(b){colliders.push({x:b[0],z:b[1],hx:b[2],hz:b[3],r:Math.hypot(b[2],b[3]),b:b[4],t:b[5],hi:false,nc:b[4]<-50?1:undefined});});
var GS=8,grid={},EMP=[];
function gridAdd(k){var ex=(k.hx===undefined?k.r:k.hx)+1,ez=(k.hx===undefined?k.r:k.hz)+1;for(var a=Math.floor((k.x-ex)/GS);a<=Math.floor((k.x+ex)/GS);a++)for(var b=Math.floor((k.z-ez)/GS);b<=Math.floor((k.z+ez)/GS);b++)(grid[(a+128)*512+b+128]||(grid[(a+128)*512+b+128]=[])).push(k);}
colliders.forEach(gridAdd);
function free(x,z,r){
  if(!SF.inside(x,z))return 0;
  var gx=Math.floor(x/GS),gz=Math.floor(z/GS),a,b,L,q;
  for(a=gx-1;a<=gx+1;a++)for(b=gz-1;b<=gz+1;b++){L=grid[(a+128)*512+b+128];if(!L)continue;for(q=0;q<L.length;q++)if(dk(L[q],x,z)<r)return 0;}
  return 1;
}
function place(n,r,fn){for(var i=0,t=0;i<n&&t<500;t++){var q=SF.rp();if(free(q.x,q.z,r)){fn(q.x,q.z);i++;}}}
// ponto livre mais próximo (espiral)
SF.near=function(x,z,r,rmax){for(var d=0;d<=rmax;d+=1.5)for(var a=0;a<6.28;a+=.4){var px=x+Math.sin(a)*d,pz=z+Math.cos(a)*d;if(free(px,pz,r))return {x:px,z:pz};}return null;};
SF.road1=function(r){for(var t=0;t<400;t++){var q=SF.rp();if(SF.road(q.x,q.z)&&free(q.x,q.z,r))return q;}return null;};


// === CASAS ENTRÁVEIS ===
var SG=[];
function wpModel(k){var m=(typeof gm!=='undefined')&&gm&&gm[k];if(!m)return null;var c=m.clone();c.visible=true;c.scale.setScalar(2.1);return c;}
var wps=[],wL={pist:.3,smg:.5,shot:.8,snip:.95,ak:.9,lmg:1,rev:.33,dmr:.9,knife:.35,bat:.8,sword:.9,pan:.5};
function mkWpn(k){
  var g=new THREE.Group(),L=wL[k]||.7,d2=mat(0x2b2d31),w=mat(0x8a5a2b),o=new THREE.Group();
  g.add(new THREE.Mesh(new THREE.BoxGeometry(.07,.1,L),d2));
  var s=new THREE.Mesh(new THREE.BoxGeometry(.06,.12,L*.35),w);s.position.set(0,-.02,L*.55);g.add(s);
  var m=new THREE.Mesh(new THREE.BoxGeometry(.05,.16,.07),d2);m.position.set(0,-.12,0);g.add(m);
  g.scale.setScalar(1.6);o.add(g);o.userData.g=g;var rm0=wpModel(k);if(rm0){o.remove(g);o.add(rm0);o.userData.g=rm0;}
  var gl2=new THREE.Mesh(new THREE.CylinderGeometry(.3,.3,1.6,8,1,true),new THREE.MeshBasicMaterial({color:0x66ccff,transparent:true,opacity:.22,blending:THREE.AdditiveBlending,depthWrite:false,side:THREE.DoubleSide}));gl2.position.y=.6;o.add(gl2);
  return o;
}
var WPN=0,MELK={bat:1,knife:1,pan:1,sword:1},MEL=['bat','knife','pan','sword','bat','knife'];
function addWp(x,y,z,k){WPN++;if(!MELK[k]&&WPN%6!==0)k=MEL[WPN%MEL.length];addWpRaw(x,y,z,k);}
function addWpRaw(x,y,z,k){var o=mkWpn(k);o.position.set(x,y,z);scene.add(o);wps.push({h:o,k:k,x:x,z:z,y:y,rs:0});}
function stepWp(dt,t){
  for(var i=0;i<wps.length;i++){var w=wps[i];
    if(w.rs>0){w.rs-=dt;if(w.rs<=0)w.h.visible=true;continue;}
    w.h.userData.g.rotation.y+=dt*1.6;w.h.position.y=w.y+Math.sin(t*3+i)*.05;
    if(!P.dead&&Math.hypot(w.x-P.x,w.z-P.z)<1.5&&Math.abs(w.y-1.2-P.gy)<2.5){
      w.h.visible=false;w.rs=240;var k=w.k;
      if(inv.indexOf(k)<0){inv.push(k);AM[k].cur=AM[k].mag;AM[k].res=AM[k].mag*3;renderInv();equip(inv.length-1);toast('🔫 '+WP[k].n+' pega!');}
      else{AM[k].res=Math.min(AM[k].mag*8,AM[k].res+AM[k].mag*2);toast('🔫 Munição de '+WP[k].n);}
    }
  }
}
function wall(ba,x0,z0,len,aX,ops,col){
  var m=WT?new THREE.MeshLambertMaterial({map:TXP,color:col}):brickM(col),pos=0;ops.sort(function(a,b){return a.c-b.c;});
  function pc(a,b,y0,y1){if(b-a<.05)return;var c=(a+b)/2,h=(b-a)/2;bx3(aX?x0+c:x0,aX?z0:z0+c,aX?h:.2,aX?.2:h,ba+y0,ba+y1,m,1);}
  ops.forEach(function(o){var a=o.c-o.w/2,b=o.c+o.w/2;pc(pos,a,0,3.2);if(o.k==='d')pc(a,b,o.lh||2.3,3.2);else{pc(a,b,0,.95);pc(a,b,2.1,3.2);}pos=b;});
  pc(pos,len,0,3.2);
}
WT=1;
HS.forEach(function(h){
  var cx=h[0],cz=h[1],sx=h[2],sz=h[3],d=h[4],ba=gh(cx,cz);
  function op(side,len){return d===side?[{c:len/2,w:1.6,k:'d'}]:[{c:len*.3,w:1.3,k:'w'},{c:len*.72,w:1.3,k:'w'}];}
  wall(ba,cx-sx/2,cz-sz/2,sx,1,op('N',sx),h[5]);wall(ba,cx-sx/2,cz+sz/2,sx,1,op('S',sx),h[5]);
  wall(ba,cx-sx/2,cz-sz/2,sz,0,op('W',sz),h[5]);wall(ba,cx+sx/2,cz-sz/2,sz,0,op('E',sz),h[5]);
  var flr=new THREE.Mesh(texBox(sx,.04,sz,woodM),woodM);flr.position.set(cx,ba+.02,cz);scene.add(flr);
  var rg=new THREE.ConeGeometry(1,2.4,4);rg.rotateY(Math.PI/4);
  var rf=new THREE.Mesh(rg,new THREE.MeshLambertMaterial({map:TXR,color:RC[(RCi++)%RC.length],side:THREE.DoubleSide}));
  rf.scale.set((sx/2+.5)/.7071,1,(sz/2+.5)/.7071);rf.position.set(cx,ba+4.4,cz);scene.add(rf);
  var tx=cx+(d==='W'?sx*.25:d==='E'?-sx*.25:1.2),tz=cz+(d==='N'?sz*.25:d==='S'?-sz*.25:1.2);
  bx3(tx,tz,.6,.4,ba,ba+.9,mat(0x6d4c2a),1);
  var kx=(d==='W'||d==='E')?(d==='W'?cx+sx/2-.9:cx-sx/2+.9):cx+sx/2-.9,kz=(d==='N'||d==='S')?(d==='N'?cz+sz/2-.9:cz-sz/2+.9):cz+sz/2-.9;
  bx3(kx,kz,.5,.5,ba,ba+1,mat(0x8a6a3a),1);
  addWp(tx,ba+1.25,tz,h[6]);
});

WT=0;
// === PRÉDIOS ACESSÍVEIS (andares, escadas, cobertura) ===
var STN=[],SHOPS=[],GSHOP=null;
function mkTower(t){
  var cx=t[0],cz=t[1],hx=t[2],hz=t[3],nf=t[4],col=t[5],d=t[6],sx=hx*2,sz=hz*2,ba=gh(cx,cz),H=3.5,f,i;
  function wops(len,door,dc){var o=[];if(door){dc=dc||.5;o.push({c:len*dc,w:2.4,k:'d',lh:2.75});var wc=dc>.6?[.2,.5]:(dc<.4?[.5,.8]:[.15,.85]);wc.forEach(function(q){o.push({c:len*q,w:1.2,k:'w'});});}else{[.2,.5,.8].forEach(function(q){o.push({c:len*q,w:1.4,k:'w'});});}return o;}
  for(f=0;f<nf;f++){var b=ba+f*H;
    wall(b,cx-hx,cz-hz,sx,1,wops(sx,f===0&&d==='N'),col);wall(b,cx-hx,cz+hz,sx,1,wops(sx,f===0&&d==='S'),col);
    wall(b,cx-hx,cz-hz,sz,0,wops(sz,f===0&&d==='W',.8),col);wall(b,cx+hx,cz-hz,sz,0,wops(sz,f===0&&d==='E',.2),col);}
  var flr=new THREE.Mesh(texBox(sx,.04,sz,woodM),woodM);flr.position.set(cx,ba+.02,cz);scene.add(flr);
  var slabs=[['Lobby','smg'],['Escritório','shot'],['Cobertura','dmr']];
  for(f=1;f<=nf;f++){
    var Sf=ba+f*H,Sp=ba+(f-1)*H,west=(f%2===1),ox0,ox1,oz0,oz1;
    if(west){ox0=cx-hx+.35;ox1=cx-hx+2.75;oz0=cz-hz+.6;oz1=oz0+8;}else{ox0=cx+hx-2.75;ox1=cx+hx-.35;oz1=cz+hz-.6;oz0=oz1-8;}
    FL.push({x0:ox0,x1:ox1,z0:oz0,z1:oz1,r:west?1:-1,h0:Sp,h1:Sf});
    var N=16;for(i=0;i<N;i++){var rise=(Sf-Sp)*(i+1)/N,zc=west?oz0+(i+.5)*8/N:oz1-(i+.5)*8/N,st=new THREE.Mesh(texBox(2.4,rise,.5,concM),concM);st.position.set((ox0+ox1)/2,Sp+rise/2,zc);scene.add(st);}
    var x0=cx-hx,x1=cx+hx,z0=cz-hz,z1=cz+hz,pcs=[[x0,ox0,z0,z1],[ox1,x1,z0,z1],[ox0,ox1,z0,oz0],[ox0,ox1,oz1,z1]];
    pcs.forEach(function(p){var w=p[1]-p[0],dd=p[3]-p[2];if(w<.05||dd<.05)return;var sm=new THREE.Mesh(texBox(w,.3,dd,concM),concM);sm.position.set((p[0]+p[1])/2,Sf-.15,(p[2]+p[3])/2);scene.add(sm);FL.push({x0:p[0],x1:p[1],z0:p[2],z1:p[3],h:Sf});});
    if(f===nf){var pm=concM;[[cx,z0-.1,hx,.15],[cx,z1+.1,hx,.15],[x0-.1,cz,.15,hz],[x1+.1,cz,.15,hz]].forEach(function(q){bx3(q[0],q[1],q[2],q[3],Sf,Sf+1.1,pm,1);});}
  }
  for(f=0;f<nf;f++){
    var Sg=ba+f*H,fx=(f%2===0)?cx+hx-1.3:cx-hx+1.3,fz=(f===0)?cz+hz-1.3:((f%2===0)?cz-hz+1.3:cz+hz-1.3);
    bx3(fx,fz,.8,.5,Sg,Sg+.9,woodM,1);bx3(f===0?cx+2.2:cx+(f%2?-2:2),f===0?cz+1.2:cz+(f%2?3:-3),.6,.6,Sg,Sg+.8,brickM(0x8a6a4a),1);
    addWp(fx,Sg+1.4,fz,['smg','shot','lmg','dmr','rev','ak'][(f+Math.floor(Math.abs(cx))%3)%6]);
  }
  STN.push({x:cx,z:cz+((d==='S')?-2.5:2.5)*0,y:ba});
}
TW.forEach(mkTower);
// divisórias, móveis e munição extra nas casas
HS.forEach(function(h){
  var cx=h[0],cz=h[1],sx=h[2],sz=h[3],d=h[4],ba=gh(cx,cz);
  if(d==='N'||d==='S')wall(ba,cx-sx*.22,cz-sz/2,sz,0,[{c:sz*.3,w:1.5,k:'d'}],0xb9ad98);else wall(ba,cx-sx/2,cz-sz*.22,sx,1,[{c:sx*.7,w:1.5,k:'d'}],0xb9ad98);
  var f1x=cx-sx*.38,f1z=cz-sz*.36;bx3(f1x,f1z,.7,.45,ba,ba+.7,woodM,1);addWp(f1x,ba+1.35,f1z,['ak','smg','pist'][Math.abs(Math.round(cx+cz))%3]);
});
// === DELEGACIA: uma das casas do mapa ===
(function(){
  var h=SF.poi.house,hx=h.x,hz=h.z,ba=h.y,xe=hx+h.hx+.15;
  var bl=mat(0x1d3f9c);
  var cv=document.createElement('canvas');cv.width=512;cv.height=128;var c2=cv.getContext('2d');
  c2.fillStyle='#16328a';c2.fillRect(0,0,512,128);c2.strokeStyle='#fff';c2.lineWidth=6;c2.strokeRect(5,5,502,118);
  c2.fillStyle='#fff';c2.font='bold 62px sans-serif';c2.textAlign='center';c2.textBaseline='middle';c2.fillText('DELEGACIA',256,68);
  var sg=new THREE.Mesh(new THREE.PlaneGeometry(5.2,1.3),new THREE.MeshBasicMaterial({map:new THREE.CanvasTexture(cv),side:THREE.DoubleSide}));
  sg.position.set(xe+.02,ba+3.6,hz);sg.rotation.y=Math.PI/2;sg.userData.sh=1;scene.add(sg);
  var band=new THREE.Mesh(new THREE.BoxGeometry(.12,.32,h.hz*2+.3),bl);band.position.set(xe-.05,ba+2.7,hz);scene.add(band);
  var rb=new THREE.Mesh(new THREE.BoxGeometry(.5,.28,1.1),new THREE.MeshBasicMaterial({color:0xd01818}));rb.position.set(xe-.2,ba+4.5,hz-1.6);scene.add(rb);
  var bb=new THREE.Mesh(new THREE.BoxGeometry(.5,.28,1.1),new THREE.MeshBasicMaterial({color:0x2a5cff}));bb.position.set(xe-.2,ba+4.5,hz+1.6);scene.add(bb);
  // poste com bandeira
  var pl=new THREE.Mesh(new THREE.CylinderGeometry(.06,.06,5,6),mat(0x555a62));pl.position.set(xe+3.2,gh(xe+3.2,hz-4.2)+2.5,hz-4.2);scene.add(pl);
  // loja de armas (Ammu-Nation) em um comércio do mapa
  var s=SF.poi.shop,sx=-16.2,y2=gh(sx-1.5,s.z);
  var gs=new THREE.Mesh(new THREE.PlaneGeometry(7,1.5),lbl('AMMU-NATION',7,1.5,'#d62828','#fff'));gs.position.set(sx-.05,y2+4.2,s.z);gs.rotation.y=-Math.PI/2;gs.userData.sh=1;scene.add(gs);
  GSHOP={x:sx-3.2,z:s.z,hx:3.4,hz:5.5,y:y2};
  STN=SF.poi.stn.map(function(p){return {x:p[0],z:p[1],y:gh(p[0],p[1])};});
  var o=SF.near(23.5,-30,1.6,40)||{x:23.5,z:-30};SF.sp=o;SF.pcars=SF.poi.pcars;
  // armas espalhadas pelo mapa (calçadas e ruas)
  var WL=['smg','shot','ak','pist','lmg','dmr','rev','snip'],k,q;
  for(k=0;k<46;k++){q=SF.rp();if(free(q.x,q.z,1.4))addWp(q.x,gh(q.x,q.z)+1.25,q.z,WL[k%WL.length]);}
  addWpRaw(STA.x+6,gh(STA.x+6,STA.z+4)+1.25,STA.z+4,'smg');
})();

// grade espacial (acelera visão, tiros e ragdoll)
var FW=null,GON=[];

// ===== SPRITES (billboards) =====
var SPT={};
function spTex(k){if(SPT[k])return SPT[k];var c=cvs(64,64),g=c[1],i;
 if(k==='bush'){[[32,40,18,'#2f6a2c'],[20,44,13,'#3d8236'],[44,44,14,'#2a5e28'],[32,32,12,'#4a9640']].forEach(function(b){g.fillStyle=b[3];g.beginPath();g.arc(b[0],b[1],b[2],0,7);g.fill();});for(i=0;i<30;i++){g.fillStyle='rgba(180,240,140,.25)';g.fillRect(14+Math.random()*36,22+Math.random()*30,2,2);}}
 else if(k==='flower'){g.strokeStyle='#2f6a2c';g.lineWidth=2;for(i=0;i<5;i++){var x=14+i*9,y=24+Math.random()*10;g.beginPath();g.moveTo(x,62);g.lineTo(x,y);g.stroke();g.fillStyle=['#e84a5f','#ffd23f','#f78fb3','#fff'][i%4];g.beginPath();g.arc(x,y,5,0,7);g.fill();g.fillStyle='#f5a623';g.fillRect(x-1,y-1,2,2);}}
 else{g.strokeStyle='#4f8a34';g.lineWidth=2.5;for(i=0;i<9;i++){var x2=8+i*6;g.beginPath();g.moveTo(x2,63);g.quadraticCurveTo(x2+Math.random()*10-5,40,x2+Math.random()*14-7,10+Math.random()*24);g.stroke();}}
 var t=new THREE.CanvasTexture(c[0]);return SPT[k]=t;}
var SPM={};function sprite(k,x,z,sz,dy){var m=SPM[k]||(SPM[k]=new THREE.SpriteMaterial({map:spTex(k),transparent:true,alphaTest:.3}));var o=new THREE.Sprite(m);o.scale.set(sz,sz,1);o.center.set(.5,0);o.position.set(x,gh(x,z)+(dy||0),z);scene.add(o);return o;}
function lbl(txt,w,h,bg,fg){var c=cvs(256,Math.round(256*h/w)),g=c[1];g.fillStyle=bg;g.fillRect(0,0,256,c[0].height);g.strokeStyle=fg;g.lineWidth=5;g.strokeRect(4,4,248,c[0].height-8);g.fillStyle=fg;g.font='bold 34px sans-serif';g.textAlign='center';g.textBaseline='middle';g.fillText(txt,128,c[0].height/2);return new THREE.MeshLambertMaterial({map:new THREE.CanvasTexture(c[0])});}
function bxm(w,h,d,m,x,y,z,ry){var b=new THREE.Mesh(new THREE.BoxGeometry(w,h,d),m);b.position.set(x,y,z);if(ry)b.rotation.y=ry;scene.add(b);return b;}

// ===== CASAS: janelas, portas, varanda, chaminé, jardim =====
(function(){var hm=mat(0xf2efe6),brk=brickM(0x9a5a48),conc=concM;
 HS.forEach(function(h,hi){
  var cx=h[0],cz=h[1],sx=h[2],sz=h[3],d=h[4],ba=gh(cx,cz),sh=mat([0x3f6b8a,0x7a3b32,0x3b6b4a,0x5a4a7a][hi%4]);
  [{x:cx-sx/2,z:cz-sz/2,len:sx,aX:1,sd:'N',sg:-1},{x:cx-sx/2,z:cz+sz/2,len:sx,aX:1,sd:'S',sg:1},{x:cx-sx/2,z:cz-sz/2,len:sz,aX:0,sd:'W',sg:-1},{x:cx+sx/2,z:cz-sz/2,len:sz,aX:0,sd:'E',sg:1}].forEach(function(w){
   function P(a,b,c,m,u,y,n){var X=w.aX?w.x+u:w.x+n,Z=w.aX?w.z+n:w.z+u;return bxm(w.aX?a:c,b,w.aX?c:a,m,X,ba+y,Z);}
   function win(u){P(1.75,.09,.3,hm,u,.91,w.sg*.18);P(1.55,.12,.22,hm,u,2.16,w.sg*.1);P(.1,1.25,.2,hm,u-.7,1.52,w.sg*.1);P(.1,1.25,.2,hm,u+.7,1.52,w.sg*.1);P(.5,1.2,.05,sh,u-.98,1.52,w.sg*.14);P(.5,1.2,.05,sh,u+.98,1.52,w.sg*.14);P(1.5,.05,.4,mat(0x6d8a3a),u,.82,w.sg*.38);}
   if(d===w.sd){var u=w.len/2;P(.12,2.4,.22,hm,u-.86,1.2,w.sg*.1);P(.12,2.4,.22,hm,u+.86,1.2,w.sg*.1);P(1.95,.14,.26,hm,u,2.42,w.sg*.1);
    P(.06,2.3,.8,mat(0x5a3a22),u-.8,1.15,w.sg*.5);P(3,.14,1.6,conc,u,.07,w.sg*.85);P(3.1,.08,1.7,sh,u,3.0,w.sg*.9);P(.1,2.9,.1,hm,u-1.4,1.5,w.sg*1.6);P(.1,2.9,.1,hm,u+1.4,1.5,w.sg*1.6);}
   else{win(w.len*.3);win(w.len*.72);}
  });
  bxm(.7,2.4,.7,brk,cx+sx*.18,ba+4.5,cz-sz*.15);bxm(.9,.12,.9,conc,cx+sx*.18,ba+5.75,cz-sz*.15);
  for(var i=0;i<5;i++){var a=rnd()*6.28,r=Math.max(sx,sz)*.7+rnd()*2;sprite(rnd()<.5?'bush':'flower',cx+Math.cos(a)*r,cz+Math.sin(a)*r,1.4+rnd()*.9);}
 });})();

// (pedestres removidos)
var peds=[];
function stepExt(dt,t){
 for(var i=0;i<peds.length;i++){var p=peds[i];p.s+=p.dir*p.sp*dt;if(p.s>88){p.s=88;p.dir=-1;}if(p.s<-88){p.s=-88;p.dir=1;}
  var x=p.al?p.line:p.s,z=p.al?p.s:p.line;p.g.position.set(x,gh(x,z)+.12+Math.abs(Math.sin(t*5+p.ph))*.03,z);
  p.g.rotation.y=p.al?(p.dir>0?0:Math.PI):(p.dir>0?Math.PI/2:-Math.PI/2);
  var w=Math.sin(t*5.5*p.sp+p.ph)*.6;p.lg[0].rotation.x=w;p.lg[1].rotation.x=-w;p.ar[0].rotation.x=-w*.7;p.ar[1].rotation.x=w*.7;}
 if(FW){FW.rotation.z+=dt*.22;for(var gi=0;gi<GON.length;gi++)GON[gi].rotation.z=-FW.rotation.z;}
 mmDraw(dt);
}
function mmDraw(){}
(function(){var tmp=[];colliders.forEach(function(k){if(k.__rsv)tmp.push(k);});tmp.forEach(function(k){colliders.splice(colliders.indexOf(k),1);});})();
function gl(x,z){return grid[(Math.floor(x/GS)+128)*512+Math.floor(z/GS)+128]||EMP;}
// nuvens
for(var c=0;c<10;c++){var g=new THREE.Group();for(var k=0;k<3;k++){var sp=new THREE.Mesh(new THREE.SphereGeometry(3+rnd()*2,8,6),new THREE.MeshBasicMaterial({color:0xffffff}));sp.position.set(k*3.5,rnd()*1.2,rnd()*2);sp.scale.y=.6;g.add(sp);}g.position.set((rnd()-.5)*160,28+rnd()*8,(rnd()-.5)*160);scene.add(g);}
// estrelas coletáveis
var coins=[],got=0,TOTAL=12;
for(var j=0;j<TOTAL;j++){
  var cx,cz,ok=false;
  while(!ok){var rq_=SF.rp();cx=rq_.x;cz=rq_.z;ok=free(cx,cz,1.5);}
  var m=new THREE.Mesh(new THREE.OctahedronGeometry(.5),new THREE.MeshLambertMaterial({color:0xffd600,emissive:0xaa8800}));
  m.bY=gh(cx,cz)+1.2;m.position.set(cx,m.bY,cz);scene.add(m);coins.push(m);
}

var hud=document.getElementById('hud');

// === AK-47 ===
scene.add(cam);
var lastShotMs=0,gun=new THREE.Group(),gx=.2,gy=-.17,gz=-.55,kick=0,cool=0,queued=0,flashT=0,fireT=null,mouseFire=false,md=null;
var fireEl=document.getElementById('fire');
var akG=new THREE.Group(),cur=akG;gun.add(akG);
var mM=mat(0x33373d),mM2=mat(0x4a4f57),mW=mat(0xa0622d),mW2=mat(0x7a4a22);
function bx(w,h,d,m,x,y,z,rx){var b=new THREE.Mesh(new THREE.BoxGeometry(w,h,d),m);b.position.set(x,y,z);if(rx)b.rotation.x=rx;cur.add(b);}
function cl(r,l,m,x,y,z){var c=new THREE.Mesh(new THREE.CylinderGeometry(r,r,l,10),m);c.rotation.x=Math.PI/2;c.position.set(x,y,z);cur.add(c);}
bx(.06,.085,.30,mM,0,0,0);          // caixa da culatra
bx(.055,.02,.28,mM2,0,.05,-.01);    // tampa
bx(.05,.09,.22,mW,0,-.015,.26);     // coronha
bx(.052,.11,.02,mM,0,-.02,.375);    // placa da coronha
bx(.04,.11,.05,mW2,0,-.095,.12,-.3);// empunhadura
bx(.01,.02,.07,mM,0,-.055,.04);     // guarda-mato
bx(.058,.055,.22,mW,0,-.012,-.24);  // guarda-mão inferior
bx(.05,.03,.2,mW,0,.04,-.23);       // guarda-mão superior
cl(.012,.3,mM,0,.012,-.45);         // cano
cl(.014,.2,mM2,0,.065,-.3);         // tubo de gás
bx(.02,.05,.02,mM,0,.04,-.58);      // base da massa de mira
bx(.016,.04,.016,mM,0,.075,-.58);   // massa de mira
cl(.018,.05,mM,0,.012,-.625);       // quebra-chamas
bx(.036,.09,.06,mM2,0,-.09,-.03,.2);   // carregador (curvo)
bx(.036,.09,.06,mM2,0,-.165,-.07,.45);
bx(.03,.015,.03,mM,0,.065,.1);
// === OUTRAS ARMAS (vêm do airdrop) ===
var WP={
  ak:{n:'AK-47',s:'AK',rate:.1,dmg:1,pel:1,spr:.006,rec:1,mz:-.65},
  pist:{n:'Pistola',s:'PST',rate:.24,dmg:1.5,pel:1,spr:.004,rec:.7,mz:-.33},
  smg:{n:'Submetralhadora',s:'SMG',rate:.06,dmg:.7,pel:1,spr:.016,rec:.6,mz:-.42},
  shot:{n:'Escopeta',s:'ESC',rate:.8,dmg:1,pel:8,spr:.12,rec:3,mz:-.7},
  snip:{n:'Sniper',s:'SNP',rate:1.1,dmg:4,pel:1,spr:0,rec:4,mz:-.88},
  lmg:{n:'Metralhadora',s:'LMG',rate:.075,dmg:1.1,pel:1,spr:.022,rec:.9,mz:-.7},
  rev:{n:'Revólver',s:'REV',rate:.5,dmg:3,pel:1,spr:.003,rec:2.2,mz:-.36},
  dmr:{n:'Fuzil DMR',s:'DMR',rate:.35,dmg:2.4,pel:1,spr:.002,rec:1.8,mz:-.8},
  knife:{n:'Faca',s:'FACA',rate:.32,dmg:2.2,pel:1,spr:0,rec:0,mz:-.3,mel:1,rng:1.7},bat:{n:'Taco',s:'TACO',rate:.62,dmg:3.2,pel:1,spr:0,rec:0,mz:-.3,mel:1,rng:2.2},sword:{n:'Espada',s:'ESPD',rate:.5,dmg:4.5,pel:1,spr:0,rec:0,mz:-.3,mel:1,rng:2.5},pan:{n:'Panela',s:'PANL',rate:.55,dmg:2.8,pel:1,spr:0,rec:0,mz:-.3,mel:1,rng:1.9}
};
var inv=['ak'],cw='ak',gm={ak:akG};
function mkG(k){var g=new THREE.Group();g.visible=false;gun.add(g);gm[k]=g;cur=g;}
mkG('pist');
bx(.04,.045,.22,mM2,0,.02,-.2);       // ferrolho
bx(.036,.03,.18,mM,0,-.01,-.19);      // armação
bx(.034,.1,.05,mW2,0,-.07,-.11,-.2);  // empunhadura
bx(.01,.02,.05,mM,0,-.035,-.18);      // guarda-mato
bx(.012,.015,.012,mM,0,.05,-.30);     // massa de mira
bx(.02,.012,.012,mM,0,.05,-.10);      // alça de mira
mkG('smg');
bx(.055,.08,.3,mM,0,0,-.1);           // corpo
bx(.05,.02,.28,mM2,0,.05,-.1);        // tampa
cl(.012,.2,mM,0,.01,-.3);             // cano
bx(.04,.1,.05,mW2,0,-.09,0,-.25);     // empunhadura
bx(.03,.03,.2,mM2,0,0,.15);           // coronha de aço
bx(.032,.14,.05,mM2,0,-.11,-.15);     // carregador
bx(.012,.03,.012,mM,0,.075,-.28);     // massa de mira
mkG('shot');
bx(.055,.075,.32,mM,0,0,-.05);        // corpo
cl(.02,.55,mM,0,.015,-.4);            // cano
cl(.016,.45,mM2,0,-.03,-.35);         // tubo do carregador
bx(.05,.045,.16,mW,0,-.03,-.3);       // bomba
bx(.05,.09,.28,mW,0,-.02,.25);        // coronha
bx(.04,.09,.05,mW2,0,-.085,.1,-.3);   // empunhadura
bx(.01,.02,.01,mM,0,.04,-.66);        // mira
mkG('knife');
bx(.015,.05,.28,mM2,0,0,-.2);bx(.028,.03,.11,mW,0,0,-.02);bx(.05,.02,.02,mM,0,0,-.07);
mkG('bat');
cl(.03,.75,mW,0,0,-.35);cl(.048,.32,mW,0,0,-.6);
mkG('sword');
bx(.022,.07,.72,mM2,0,0,-.42);bx(.2,.025,.035,mM,0,0,-.06);bx(.03,.03,.16,mW2,0,0,.04);
mkG('pan');
cl(.13,.03,mM,0,0,-.38);bx(.03,.03,.3,mW2,0,0,-.12);
mkG('lmg');
bx(.06,.09,.42,mM,0,0,-.15);bx(.05,.02,.4,mM2,0,.055,-.15);cl(.016,.4,mM,0,.01,-.55);bx(.06,.1,.26,mM2,0,-.09,-.05);bx(.045,.09,.05,mW2,0,-.09,.05,-.25);bx(.04,.09,.24,mW,0,-.01,.28);
mkG('rev');
bx(.04,.05,.14,mM,0,.01,-.05);cl(.012,.22,mM2,0,.025,-.2);cl(.026,.09,mM2,0,0,-.04);bx(.034,.09,.045,mW,0,-.07,.01,-.3);
mkG('dmr');
bx(.05,.07,.4,mM,0,0,-.1);cl(.014,.5,mM2,0,.01,-.55);bx(.04,.09,.3,mW,0,-.015,.22);bx(.03,.1,.04,mW2,0,-.085,0,-.2);bx(.03,.04,.16,mM2,0,.065,-.1);
mkG('snip');
bx(.05,.075,.35,mM,0,0,-.05);         // corpo
cl(.014,.55,mM,0,.01,-.55);           // cano longo
cl(.02,.05,mM2,0,.01,-.85);           // freio de boca
cl(.03,.25,mM2,0,.085,-.1);           // luneta
cl(.036,.03,mM,0,.085,-.24);          // lente frontal
bx(.015,.03,.03,mM,0,.055,-.04);      // suporte
bx(.015,.03,.03,mM,0,.055,-.17);
bx(.05,.1,.3,mW,0,-.02,.27);          // coronha
bx(.035,.07,.06,mM2,0,-.07,-.03);     // carregador
bx(.04,.09,.05,mW2,0,-.085,.1,-.3);   // empunhadura
cur=akG;
for(var gk in gm)gm[gk].visible=(gk===cw);
wpRefresh();shopGunsRefresh();      // alça de mira
function wpRefresh(){for(var i=0;i<wps.length;i++){var w=wps[i];if(w.real)continue;var rm=wpModel(w.k);if(rm){w.h.remove(w.h.userData.g);w.h.add(rm);w.h.userData.g=rm;w.real=1;}}}
function shopGunsRefresh(){var ks=['ak','smg','shot','pist','rev','dmr','lmg','snip'];SG.forEach(function(g,i){var m=gm[ks[i%ks.length]];if(!m)return;while(g.children.length)g.remove(g.children[0]);var c=m.clone();c.visible=true;c.rotation.y=-Math.PI/2;c.scale.setScalar(1.15);g.add(c);});}
var flash=new THREE.Group(),fm=new THREE.MeshBasicMaterial({color:0xffd27a,transparent:true,opacity:.95,blending:THREE.AdditiveBlending,depthWrite:false,side:THREE.DoubleSide});
var f1=new THREE.Mesh(new THREE.PlaneGeometry(.2,.2),fm),f2=new THREE.Mesh(new THREE.PlaneGeometry(.2,.2),fm),f3=new THREE.Mesh(new THREE.PlaneGeometry(.3,.1),fm);
f2.rotation.z=Math.PI/4;f3.rotation.y=Math.PI/2;f3.position.z=-.08;
flash.add(f1,f2,f3);flash.position.set(0,.012,-.68);flash.visible=false;gun.add(flash);
var fl=new THREE.PointLight(0xffaa55,0,7);fl.position.set(0,.02,-.8);gun.add(fl);
cam.add(gun);
function placeGun(){var hw=Math.tan(36*Math.PI/180)*.55*cam.aspect;gx=Math.max(.08,Math.min(.2,hw*.6));}
placeGun();
// projéteis
var bullets=[],parts=[],bGeo=new THREE.CylinderGeometry(.013,.013,.7,6),pGeo=new THREE.BoxGeometry(.06,.06,.06);
bGeo.rotateX(Math.PI/2);
var bM=new THREE.MeshBasicMaterial({color:0xffe08a,transparent:true,opacity:.95,blending:THREE.AdditiveBlending,depthWrite:false});
var spM=new THREE.MeshBasicMaterial({color:0xffc94d}),duM=new THREE.MeshBasicMaterial({color:0xcdb98a});
var MUZ=new THREE.Vector3(0,.012,-.65),tv=new THREE.Vector3(),fw=new THREE.Vector3(),AC=null,nb=null;
function unlockAudio(){try{if(!AC)AC=new(window.AudioContext||window.webkitAudioContext)();if(AC.state==='suspended')AC.resume();}catch(e){}}
function sfx(vv){vv=(vv==null?1:vv)*ST.vsfx;
  if(!AC)return;
  try{
    if(!nb){var n=AC.sampleRate*.2|0;nb=AC.createBuffer(1,n,AC.sampleRate);var d=nb.getChannelData(0);for(var i=0;i<n;i++)d[i]=(Math.random()*2-1)*Math.pow(1-i/n,3);}
    var s=AC.createBufferSource(),f=AC.createBiquadFilter(),g=AC.createGain(),o=AC.createOscillator(),og=AC.createGain(),T=AC.currentTime;
    s.buffer=nb;f.type='lowpass';f.frequency.value=2200;g.gain.value=.45*vv;
    s.connect(f);f.connect(g);g.connect(AC.destination);s.start(T);
    o.frequency.setValueAtTime(160,T);o.frequency.exponentialRampToValueAtTime(40,T+.1);
    og.gain.setValueAtTime(.5*vv,T);og.gain.exponentialRampToValueAtTime(.001,T+.12);
    o.connect(og);og.connect(AC.destination);o.start(T);o.stop(T+.13);
  }catch(e){}
}
function burst(p,m){for(var i=0;i<Math.max(1,Math.round([3,5,7][gq]*ST.part));i++){var q=new THREE.Mesh(pGeo,m);q.position.copy(p);scene.add(q);parts.push({m:q,x:(Math.random()-.5)*4,y:Math.random()*4,z:(Math.random()-.5)*4,l:.4});}}
function shoot(){
  var W=WP[cw],A=AM[cw];
  if(W.mel){if(MPX.melee)MPX.melee();return;}
  if(rl>0)return;
  if(A.cur<=0){if(A.res>0)startReload();else if(Date.now()-lastNo>900){lastNo=Date.now();toast('Sem munição!');}return;}
  A.cur--;if(A.cur===0&&A.res>0)setTimeout(startReload,350);cool=Math.max(cool,W.rate);
  kick=W.pel>1?1.6:(W.rec>3?2:1);
  P.pitch=Math.min(1.1,P.pitch+(.004+Math.random()*.004)*W.rec);P.yaw+=(Math.random()-.5)*.004*W.rec;
  for(var pi=0;pi<W.pel;pi++)shoot1(W);
  flashT=.05;flash.visible=true;flash.rotation.z=Math.random()*6.28;try{sfx();heardShot();enemyHear();if(zm.on&&mp.host)zNoise(P.x,P.z,zLoud(cw));if(MPX.fire)MPX.fire(cw);if(MPX.fx)MPX.fx(4,tv);}catch(errF){console.error(errF);}
}
var aimT=new THREE.Vector3();
function shoot1(W){
  var S=W.spr*(1-ads*.65)*(crouch?.8:1);
  if(MPX.aim&&MPX.aim(tv,aimT,1)){fw.copy(aimT).sub(tv).normalize();fw.x+=(Math.random()-.5)*S;fw.y+=(Math.random()-.5)*S;fw.z+=(Math.random()-.5)*S;fw.normalize();}
  else{tv.copy(MUZ);gun.localToWorld(tv);fw.set((Math.random()-.5)*S,(Math.random()-.5)*S,-1).applyQuaternion(cam.quaternion);
  fw.multiplyScalar(60).add(cam.position).sub(tv).normalize();}
  var m=new THREE.Mesh(bGeo,bM);m.position.copy(tv).addScaledVector(fw,.3);
  m.lookAt(m.position.clone().add(fw));scene.add(m);
  bullets.push({m:m,v:fw.clone().multiplyScalar(110),a:0,d:W.dmg});
}
function stepFx(dt){
  for(var i=bullets.length-1;i>=0;i--){
    var b=bullets[i],p=b.m.position,n=Math.ceil(110*dt/.3),hit=0;b.a+=dt;
    for(var s=0;s<n&&!hit;s++){
      p.x+=b.v.x*dt/n;p.y+=b.v.y*dt/n;p.z+=b.v.z*dt/n;
      if(p.y<=gh(p.x,p.z)+.03){hit=2;break;}
      var L=gl(p.x,p.z);for(var c=0;c<L.length;c++)if(hitK(L[c],p)){hit=1;break;}
      if(!hit)for(var cq=0;cq<cars.length;cq++){if(inCar(cars[cq],p)){hit=carShot(cars[cq],p,b);break;}}
      if(!hit&&MPX.pvp&&MPX.pvp(p,b))hit=3;
      if(!hit)for(var ei=0;ei<enemies.length;ei++){var en=enemies[ei];if(en.dead)continue;var eg=gh(en.x,en.z);if(Math.hypot(p.x-en.x,p.z-en.z)<.55&&p.y>eg&&p.y<eg+(en.cr>.5?1.4:2.08)){hitEnemy(en,(p.y-eg>(en.cr>.5?1:1.55)?2:1)*b.d,b.v.clone().normalize(),p.y);hit=3;break;}}
    }
    if(hit){burst(p,hit===2?duM:(hit===3?redM:spM));if(MPX.hm)MPX.hm(hit);if(MPX.fx)MPX.fx(hit,p);}
    if(hit||b.a>1.8||Math.abs(p.x)>230||Math.abs(p.z)>330){scene.remove(b.m);bullets.splice(i,1);}
  }
  for(var j=parts.length-1;j>=0;j--){
    var q=parts[j];q.l-=dt;q.y-=12*dt;
    q.m.position.x+=q.x*dt;q.m.position.y+=q.y*dt;q.m.position.z+=q.z*dt;
    q.m.scale.setScalar(Math.max(.01,q.l/.4));
    if(q.l<=0){scene.remove(q.m);parts.splice(j,1);}
  }
}

// jogador
var P={x:0,z:8,yaw:0,pitch:0,hp:100,dead:false,ar:0,hm:0,sta:100,gy:gh(0,8)};
var jx=0,jy=0,keys={};

// controles touch: esquerda = andar (joystick dinâmico), direita = olhar
var stick=document.getElementById('stick'),knob=document.getElementById('knob');
var RAD=55,sT=null,lT=null,sx=0,sy0=0,lx=0,ly=0,touched=false;
function look(x,y){
  if(vm!=='foot'){if(vm==='drive'){orbY-=(x-lx)*.006;orbP=Math.max(-.5,Math.min(.9,orbP+(y-ly)*.004));orbT=0;}lx=x;ly=y;return;}
  var sm=ST.sens*(ads>.5?ST.sensA:1);P.yaw-=(x-lx)*0.006*(cam.fov/72)*sm;
  P.pitch=Math.max(-1.1,Math.min(1.1,P.pitch-(y-ly)*0.005*(cam.fov/72)*sm));
  lx=x;ly=y;
}
function down(id,x,y){
  if(P.dead){tryRestart();return;}
  var ui=uiAt(x,y);if(ui){uiAct(ui);return;}
  var fr=fireEl.getBoundingClientRect();
  if(x>=fr.left&&x<=fr.right&&y>=fr.top&&y<=fr.bottom){if(fireT===null){fireT=id;fireEl.classList.add('on');}return;}
  if(x<innerWidth/2){
    if(sT!==null)return;
    sT=id;sx=x;sy0=y;jx=jy=0;
    var cx=Math.max(73,x),cy=Math.max(73,Math.min(innerHeight-73,y));
    stick.style.left=(cx-65)+'px';stick.style.top=(cy-65)+'px';stick.style.bottom='auto';
    knob.style.transform='';
  }else{
    if(lT!==null)return;
    lT=id;lx=x;ly=y;
  }
}
function move(id,x,y){
  if(id===sT){
    var dx=x-sx,dy=y-sy0,d=Math.hypot(dx,dy);
    if(d>RAD){dx*=RAD/d;dy*=RAD/d;}
    knob.style.transform='translate('+dx+'px,'+dy+'px)';
    if(Math.hypot(dx,dy)<RAD*.15){jx=jy=0;}else{jx=dx/RAD;jy=dy/RAD;}
  }else if(id===lT){look(x,y);}
}
function up(id){
  if(id===sT){sT=null;jx=jy=0;knob.style.transform='';stick.style.left='';stick.style.top='';stick.style.bottom='';}
  else if(id===lT)lT=null;
  else if(id===fireT){fireT=null;fireEl.classList.remove('on');}
}
function sync(e){
  var ids=[];
  for(var i=0;i<e.touches.length;i++)ids.push(e.touches[i].identifier);
  if(sT!==null&&ids.indexOf(sT)<0)up(sT);
  if(lT!==null&&lT!=='m'&&ids.indexOf(lT)<0)up(lT);
  if(fireT!==null&&ids.indexOf(fireT)<0)up(fireT);
}
function resetAll(){if(sT!==null)up(sT);if(lT!==null)up(lT);if(fireT!==null)up(fireT);mouseFire=false;fireEl.classList.remove('on');}
var opt={passive:false};
addEventListener('touchstart',function(e){
  if(uiBlock(e))return;
  touched=true;e.preventDefault();unlockAudio();
  for(var i=0;i<e.changedTouches.length;i++){var t=e.changedTouches[i];down(t.identifier,t.clientX,t.clientY);}
  sync(e);
},opt);
addEventListener('touchmove',function(e){
  if(uiBlock(e))return;
  e.preventDefault();
  for(var i=0;i<e.changedTouches.length;i++){var t=e.changedTouches[i];move(t.identifier,t.clientX,t.clientY);}
},opt);
function tEnd(e){
  if(uiBlock(e))return;
  unlockAudio();
  for(var i=0;i<e.changedTouches.length;i++)up(e.changedTouches[i].identifier);
  sync(e);
}
addEventListener('touchend',tEnd,opt);
addEventListener('touchcancel',tEnd,opt);
// mouse (desktop): arrastar para olhar
addEventListener('mousedown',function(e){if(touched||uiBlock(e))return;unlockAudio();if(e.button===2){adsOn=true;return;}if(P.dead){tryRestart();return;}var u=uiAt(e.clientX,e.clientY);if(u){uiAct(u);return;}var r=fireEl.getBoundingClientRect();if(e.clientX>=r.left&&e.clientX<=r.right&&e.clientY>=r.top&&e.clientY<=r.bottom){mouseFire=true;fireEl.classList.add('on');return;}lT='m';lx=e.clientX;ly=e.clientY;md={t:Date.now(),x:lx,y:ly};});
addEventListener('mousemove',function(e){if(touched||lT!=='m')return;look(e.clientX,e.clientY);});
addEventListener('mouseup',function(e){if(e.button===2){adsOn=false;return;}mouseFire=false;fireEl.classList.remove('on');if(lT==='m'){lT=null;if(md&&Date.now()-md.t<250&&Math.hypot(e.clientX-md.x,e.clientY-md.y)<6)queued=1;}});
addEventListener('blur',resetAll);
document.addEventListener('visibilitychange',resetAll);
document.addEventListener('contextmenu',function(e){e.preventDefault();});

// teclado (desktop)
function uiBlock(e){var t=e.target;return !!(t&&t.closest&&t.closest('#mp,#pause,#pbtn,#set,#shop,#gshop'));}
addEventListener('keydown',function(e){if(e.target&&e.target.tagName==='INPUT')return;if(e.code==='Escape'){if(MPX.toggle)MPX.toggle();return;}if(inMenu||paused)return;if(e.code==='KeyX'&&!e.repeat)doPunch();if(e.code==='KeyZ'&&!e.repeat)doPush();if(e.code==='KeyT'&&MPX.tps&&!e.repeat)MPX.tps();if(e.code==='KeyL'&&MPX.fl&&!e.repeat)MPX.fl();if(e.code==='KeyB'&&!e.repeat){if(nearGun&&MPX.gbuy)MPX.gbuy();else if(MPX.buy)MPX.buy();}keys[e.code]=1;unlockAudio();if(e.code>='Digit1'&&e.code<='Digit9'&&!e.repeat)equip(+e.code.slice(5)-1);if(e.code==='KeyE'){if(crateNear())openCrate();else carAct();}if(e.code==='KeyR')startReload();if(e.code==='KeyC')crouch=!crouch;if(e.code==='KeyV'){if(vm==='drive')toggleView();else jumpReq=true;}if(e.code==='KeyH')useKit();if(e.code==='KeyQ'&&!e.repeat)cycleW(-1);if((e.code==='Tab'||e.code==='BracketRight')&&!e.repeat){cycleW(1);e.preventDefault();}if(e.code==='BracketLeft'&&!e.repeat)cycleW(-1);if(e.code==='KeyG')throwFlare();if(P.dead&&(e.code==='Space'||e.code==='Enter'))tryRestart();if(e.code==='Space')e.preventDefault();});
addEventListener('keyup',function(e){keys[e.code]=0;});

addEventListener('resize',function(){
  cam.aspect=innerWidth/innerHeight;cam.updateProjectionMatrix();placeGun();R.setSize(innerWidth,innerHeight);
});

// === INIMIGOS ===
var VR=28,HALF=62*Math.PI/180,NEN=18;   // alcance 20 m, campo de visão de 70° só à frente
var enemies=[],ebul=[],spawnQ=[],kills=0,dmgA=0,deadAt=0;
var hpEl=document.getElementById('hpt'),hpBar=document.getElementById('hpbar'),dmgEl=document.getElementById('dmg'),overEl=document.getElementById('over');
var redM=new THREE.MeshBasicMaterial({color:0xff4433});
var eBG=new THREE.SphereGeometry(.09,6,6),eBM=new THREE.MeshBasicMaterial({color:0xff3b30});
var gM=mat(0x222222),legM=mat(0x3a3f4a),eyeW=new THREE.MeshBasicMaterial({color:0xffffff}),eyeB=new THREE.MeshBasicMaterial({color:0x111111});
var coneI=new THREE.MeshBasicMaterial({color:0xffe066,transparent:true,opacity:.22,depthWrite:false,side:THREE.DoubleSide});
var coneA=new THREE.MeshBasicMaterial({color:0xff2a2a,transparent:true,opacity:.32,depthWrite:false,side:THREE.DoubleSide});
var cg=new THREE.BufferGeometry(),cpos=[0,0,0],cidx=[],CN=16;
for(var ci=0;ci<=CN;ci++){var ca=-HALF+2*HALF*ci/CN;cpos.push(Math.sin(ca)*VR,0,-Math.cos(ca)*VR);}
for(var cj=1;cj<=CN;cj++)cidx.push(0,cj,cj+1);
cg.setAttribute('position',new THREE.Float32BufferAttribute(cpos,3));cg.setIndex(cidx);

function adiff(a,b){var d=b-a;while(d>Math.PI)d-=2*Math.PI;while(d<-Math.PI)d+=2*Math.PI;return d;}
function los(ax,az,bx,bz,ya,yb){
  if(ya===undefined)ya=gh(ax,az)+1.5;if(yb===undefined)yb=gh(bx,bz)+1.5;
  var dx=bx-ax,dz=bz-az,d=Math.hypot(dx,dz),n=Math.ceil(d/.25);
  for(var s=1;s<n;s++){var u=s/n,x=ax+dx*u,z=az+dz*u,y=ya+(yb-ya)*u,L=gl(x,z);
    for(var c=0;c<L.length;c++){var k=L[c];if(y>=k.b&&y<=k.t&&(k.hx===undefined?Math.hypot(x-k.x,z-k.z)<k.r*.75:dk(k,x,z)<=0))return false;}}
  return true;
}
function hudHp(){hpEl.textContent='❤️ '+Math.max(0,P.hp)+' 🛡'+Math.round(P.ar)+' ⛑'+Math.round(P.hm)+' · 💀 '+kills;hpBar.firstChild.style.width=Math.max(0,P.hp)+'%';hpBar.firstChild.style.background=P.hp>50?'#4cd964':(P.hp>25?'#ffcc00':'#ff3b30');}
function hurt(n,hy){
  if(P.dead)return;
  if(hy>cam.position.y-.25){n*=1.5;if(P.hm>0){var a2=Math.min(P.hm,n*.5);P.hm-=a2;n-=a2;}}
  else if(P.ar>0){var a3=Math.min(P.ar,n*.6);P.ar-=a3;n-=a3;}
  n=Math.max(1,Math.round(n));healT=0;
  P.hp-=n;dmgA=1;hudHp();P.pitch=Math.min(1.1,P.pitch+.02);try{if(navigator.vibrate)navigator.vibrate(40);}catch(e){}
  if(P.hp<=0){P.dead=true;deadAt=Date.now();overEl.style.display='flex';resetAll();if(MPX.dead)MPX.dead();}
}
function tryRestart(){if(Date.now()-deadAt>(MPX.on&&MPX.on()?2500:700)){if(MPX.respawn)MPX.respawn();else location.reload();}}
function newTarget(e){var bx0=e.pc?e.pc.x:e.x,bz0=e.pc?e.pc.z:e.z,sp0=e.pc?26:40;for(var t=0;t<8;t++){e.tx=bx0+(Math.random()-.5)*sp0;e.tz=bz0+(Math.random()-.5)*sp0;if(free(e.tx,e.tz,1.2))break;}e.pt=0;}
var camoT=(function(){var c=document.createElement('canvas');c.width=c.height=64;var x=c.getContext('2d');x.fillStyle='#4b5d2a';x.fillRect(0,0,64,64);var cs=['#35421d','#6b5a34','#2a3016','#7a8a4a'];for(var i=0;i<46;i++){x.fillStyle=cs[i%4];x.beginPath();x.ellipse(Math.random()*64,Math.random()*64,3+Math.random()*8,2+Math.random()*5,Math.random()*3,0,6.3);x.fill();}var t=new THREE.CanvasTexture(c);t.wrapS=t.wrapT=THREE.RepeatWrapping;return t;})();
var vestM=mat(0x3a4224),bootM=mat(0x1b1a18),gloveM=mat(0x26262a),woodM=mat(0x5a3b1e);
function tint(e,c){if(e.bm)e.bm.color.setHex(c);}
function applyType(e){var r=Math.random(),th=Math.min(kills*.025,.4);
 if(r<.22){e.type='patrulha';e.hp=3;e.spd=1;e.acc=1.6;e.cdm=.7;e.dmg=.6;tint(e,0x9fb4d8);}
 else if(r<.7-th){e.type='policial';e.hp=5;e.spd=1;e.acc=1.2;e.cdm=.8;e.dmg=.7;}
 else if(r<.82-th*.6){e.type='militar';e.hp=8;e.spd=1.05;e.acc=1.05;e.cdm=.9;e.dmg=.9;tint(e,0x4b5d2a);}
 else if(r<.93-th*.5){e.type='swat';e.hp=11;e.spd=1.1;e.acc=1;e.cdm=1;e.dmg=1;tint(e,0x3a4252);}
 else{e.type='pesado';e.hp=18;e.spd=1;e.acc=.9;e.cdm=1;e.dmg=1.3;tint(e,0x1d2230);}e.hp*=DIFM[DIFI];e.dmg*=1+.25*DIFI;}
// === MODELO HUMANO (First.fbx) com skin: camuflagem militar (inimigos) / roupa civil (jogador) ===
var HMD={nv:674,ni:3582,groups:[[0, 0, 843], [1, 843, 627], [2, 1470, 528], [3, 1998, 516], [4, 2514, 372], [5, 2886, 324], [6, 3210, 372]],b64:"9vu1OpAEwvsFPgIDiPgnPT4C4fjYOiADovvSOnoFc/vLPoUD/PfZPaoCh/jyOgcEf/SaLDsBHvHALIsB/u+LJbr+u/GPJY/+v/o/DIL/qfwkDHEAXvuzBMYAPvqzBFsAAAACP83+v/6xPs3+v/6xPs3+AAACP83+z/5nO/X8AAD5O/X8Jv8/J4v8Hf+QLtn7AABUL9n7AABZJ4v8Av/IJrL7//59LuH6AABAL+D64//sJqz7tvoOLFwChPo6Ly0ChPoeL/3+tvrgK/v+5fkWLOQCr/koL68CnvkJL57+zvnRK5/+BP2SKecD5/zxLuACsvykKdMEmvzvLs4D4P4HOCb7AADYOCb7sP4nODL6AAAoOTn6OflROBUCOfl5OFj/Jfn1N/wC7/hNOG7+KPxKOI8E0PsnOHYFAABwLyoDAAD1OBMF4P4jOBMFHf+tLioDAABaLyMEAADlOAwG1/4FOAsGC/+6LiME5/zVLm/8KPwuOG/8ZfzFLpr7q/tEOJj7AACaJ6MEJv/eJ68EAABCJ40FCf+qJ6IFBP15Kb/8hvxXKer79vsVO2n9wvvkPQj/lvtmO5H8dfurPob+m/6TP2j+k/7ZOx/8v/7TPlADAABcJlADKf8RJUACKf8RJVz/AAB9Jln9AACZOxUFAAAjP1ADz/4HOxUFAADfOwUGsP42OwgGAAB1PBz8tPIRMAMD7vNAMwoC7vMpM9r/8fK4L1n/4fhEO/b+dPiDOx/+iPgRPQ4ArfhcDMQAB/mzBDABm/6zP7oDKf8RJUACDf35JzYExfrpKvr+Df3gJ9f84fnrKpT+svyjJ/b7Kf8RJVz/AABcJlADxfocK2oCxPzLJyAF8PkrK+sCAAB9Jln9qfwkDPwBtvpDDMQDOfqzBMsCXvuzBLsBnPhkDJoC/fizBFMCD//5HZoBD//5HS7/xfocK2oCxfrpKvr+S/m+Hub+MfnYHscBDf35JzYEPfxkHkUDDf3gJ9f8SfxYHhj9fv29FRoAfv29FbMBG/24E6ABG/24EzIAY/k9FtMBdfktFu3/f/kTFAsAb/kfFL4Bhfv7FcwCV/vqE5wCjfvzFbn+X/vkE/f+4P3DF///vPsDGHb+a/lIGMz/svsMGAED4P3DF8gBV/laGOoBqfwkDPwBqfwkDHEArfhcDMQAnPhkDJoCtvpDDMQDv/o/DIL/j/W6NgoA3fXMNEr/KfbPMWz/KfakMc4BUvXmL6kCpfWfL/7/3fVZNIUCj/XSNvIBFPfqOvH/FPcKOz8CzvdhNDL/cvdZOAf/cvfBN+8CzvcoNBMCafe3N+gDgvjBM58CbfFxLEf+Q/BBJmr86fRaLNn+BvIPJt/88fK4L1n/pfWfL/7/j/BaI978nfCeJGr9QPBYJCz+BfDyIv/94+9pJDX+eu8MIwz+PO+YI/38ue/IJH79GvBHJV78zO9mJDP7dfA3JVT8VPBOJCT7ee/IIWz9BPCvIWD9y+8zI3X6U/AcI2b6J/FOIYf6nvBnIZT6jvAWIj/8O+9UIl38IvCDIkL6JvA6Iyz6bvAjIpn5avDBIbr5D/AAIbX7hPHtHwH6Q/E4H7H6TfB0IMX82PBaILj8YvHCIJf73fEcH6P6wvHhH/v5n/EeH4r7X/EpH4/7MfAWJAL77u8iJAn77e9rI5j6MfBfI5D6kPAdIpz5jfC7Ib35ZfB3IkX6afAuIy76/u+LJbr+u/GPJY/+Q/BBJmr8BvIPJt/8mPvcAjUBdPtKBEoBdPtKBM4CmPvcAs4COflKBM4C2/jcAs4C2/jcAjUBOflKBEoBOflKBGoA2/jcAkgAdPtKBGoAmPvcAkgAE/wNAFgByfcNAFgByfcjAGoAE/wjAGoAyfcAAAX+RPgeAVv9AviUAAL7yfcAAAL7gfjKAfv+rfvKAfv+gfioAWIAE/wAAM4CrftuAc4CgfhuAc4CyfcAAM4CrfuoAWIA1vuUAAL7E/wAAAL7rfseAVv9E/wAAAX+E/wYAFb/yfcYAFb/rfuBAUv+gfiBAUv+v/7TPlADAAAjP1ADAAAjP1ADv/7TPlADv/6xPs3+v/7TPlADR/52QYwCR/5VQFYAv/6xPs3+AAACP83+AAAjP1ADAADDQXUCAAACP83+AACjQAP/AACZRiIEAACESNEDgv52SIwDhf6dRtIDAACYRv4EAADMSKEEL/60SE4EK/6bRpsEAAAbSucChf70Sb4CAACwSokDO/5/SlcDnf2YSWMCZv1oSL8CB/0BSt0CvfyUSEQDYv2kRukCs/yfRm4DtPyVRrr/xPykSML/4fyQSA7+1PxyRu392PuQRrv/6/vJSMP/Dfy1SOD9/ftxRsH9R/1BSsL/W/0YSiL+lvzDSsX/r/yWSuz9nf2wSQv9Zv11SKv8Bf0bSpb8uvyjSCr8Yv1WRmb8rvxdRuf7i/6mQXn/a/20Qo//gP0+QrX9kv41QYH9v/1QQn78nv62Qf/7AADrQGb9AACGQcv7cv4jS8D/eP7kSg7+Hv7vS8T/Kv6lS8r9AABkS7//AAAcSwD+AABATMP/AADrS7T9AAAzSof8hf4NSq78AADMSun7Ov6cShn8eP7WSmoBW/0ISlgBKf6VS7UBsPyFSpMBAAARS3kBAADdS8sBnv5QQ7cCv/27Q10CgP1AQ0cBkv5WQlABf/3iQ0z8kv6xQ2H7hf5URmz7AABaRhf7AACjQxT7gv6KSNb7Lf7NSBf7AACdSJH7AADqSMP63fx2RKf/+/wfRNH9BfxNRLD/Jfz9Q679yfzHQ9T7f/3oRL0C+/zDRGQBJv1TQ9MC1fy1RD8DKvyXRJcB0vzMQosB1PykRnoB/vueRqsB4fyKSGwBDvyvSJ0BAAAbQ98CAACyRNADkv7LRIwD5//FQqgDAABoRJ8EO/6JREsENv7zQmEDCgS1OpAEHwfYOiADeAcnPT4CPgQFPgIDXgTSOnoFeQfyOgcEBAjZPaoCjQTLPoUDgQuaLDsBRQ6PJY/+AhCLJbr+4g7ALIsBQQU/DIL/wgWzBFsAogSzBMYAVwMkDHEAQQGxPs3+QQGxPs3+MQFnO/X82gA/J4v84wCQLtn7/gDIJrL7AQF9LuH6SgUOLFwCSgXgK/v+fAUeL/3+fAU6Ly0CGwYWLOQCMgbRK5/+YgYJL57+UQYoL68C/AKSKecDGQPxLuACTgOkKdMEZgPvLs4DIAEHOCb7UAEnODL6xwZ5OFj/xwZROBUCEQdNOG7+2wb1N/wC2ANKOI8EMAQnOHYF4wCtLioDIAEjOBMF9QC6LiMEKQEFOAsGGQPVLm/82AMuOG/8mwPFLpr7VQREOJj72gDeJ68E9wCqJ6IF/AJ5Kb/8egNXKer7CgQVO2n9PgTkPQj/agRmO5H8bQHZOx/8ZQGTP2j+iwSrPob+QQHTPlAD1wARJVz/1wARJUACMQEHOxUFUAE2OwgGTA0RMAMDDw24L1n/EgwpM9r/EgxAMwoCHwdEO/b+jAeDOx/+eAcRPQ4AUwdcDMQA+QazBDABZQGzP7oD1wARJUAC8wL5JzYEOwXpKvr+8wLgJ9f8HwbrKpT+TgOjJ/b71wARJVz/OwUcK2oCPAPLJyAFEAYrK+sCVwMkDPwBogSzBLsBxwWzBMsCSgVDDMQDAwezBFMCZAdkDJoC8QD5HS7/8QD5HZoBOwUcK2oCzwbYHscBtQa+Hub+OwXpKvr+8wL5JzYEwwNkHkUDtwNYHhj98wLgJ9f8ggK9FRoA5QK4EzIA5QK4E6ABggK9FbMBnQY9FtMBkQYfFL4BgQYTFAsAiwYtFu3/ewT7FcwCqQTqE5wCoQTkE/f+cwTzFbn+RAQDGHb+IALDF///lQZIGMz/IALDF8gBTgQMGAEDqQZaGOoBVwMkDHEAVwMkDPwBZAdkDJoCUwdcDMQASgVDDMQDQQU/DIL/cQq6NgoAIwrMNEr/1wnPMWz/WwqfL/7/rgrmL6kC1wmkMc4BIwpZNIUCcQrSNvIB7AgKOz8C7AjqOvH/jghZOAf/MghhNDL/jgjBN+8CMggoNBMCfgfBM58Clwi3N+gDvQ9BJmr8kw5xLEf++g0PJt/8FwtaLNn+WwqfL/7/Dw24L1n/cQ9aI978+w/yIv/9wA9YJCz+Yw+eJGr9hhAMIwz+HRBpJDX+xBCYI/38NBBmJDP75g9HJV78RxDIJH79rA9OJCT7iw83JVT8/A+vIWD9hxDIIWz9NRAzI3X6Yg9nIZT62Q5OIYf6rQ8cI2b6cg8WIj/8xRBUIl383g+DIkL6lg/BIbr5kg8jIpn52g86Iyz68Q8AIbX7vQ44H7H6fA7tHwH6KA9aILj8sw90IMX8ng7CIJf7Iw4cH6P6Pg7hH/v5YQ4eH4r7oQ4pH4/7zw8WJAL7EhAiJAn7ExBrI5j6zw9fI5D6cw+7Ib35cA8dIpz5mw93IkX6lw8uIy76AhCLJbr+RQ6PJY/+vQ9BJmr8+g0PJt/8aATcAjUBaATcAs4CjARKBM4CjARKBEoBJQfcAs4CxwZKBM4CJQfcAjUBJQfcAkgAxwZKBGoAxwZKBEoBaATcAkgAjARKBGoA7QMNAFgB7QMjAGoANwgjAGoANwgNAFgBNwgAAAX+NwgAAAL7/geUAAL7vAceAVv9fwfKAfv+UwTKAfv+fweoAWIA7QMAAM4CNwgAAM4CfwduAc4CUwRuAc4CUwSoAWIA7QMAAAL7KgSUAAL7UwQeAVv97QMAAAX+7QMYAFb/NwgYAFb/UwSBAUv+fweBAUv+QQHTPlADQQHTPlADQQGxPs3+uQFVQFYAuQF2QYwCQQHTPlADQQGxPs3+ewGdRtIDfgF2SIwD1QGbRpsE0QG0SE4EewH0Sb4CxQF/SlcDmgJoSL8CYwKYSWMCQwOUSEQD+QIBSt0CngKkRukCTQOfRm4DTAOVRrr/LANyRu39HwOQSA7+PAOkSML/KASQRrv/AwRxRsH98wO1SOD9FQTJSMP/pQIYSiL+uQJBSsL/UQOWSuz9agPDSsX/mgJ1SKv8YwKwSQv9RgOjSCr8+wIbSpb8ngJWRmb8UgNdRuf7dQGmQXn/bgE1QYH9gAI+QrX9lQK0Qo//YgG2Qf/7QQJQQn78iAHkSg7+jgEjS8D/1gGlS8r94gHvS8T/ewENSq78xgGcShn8pQIISlgBiAHWSmoBUAOFSpMB1wGVS7UBYgFQQ7cCbgFWQlABgAJAQ0cBQQK7Q10CbgGxQ2H7gQLiQ0z8ewFURmz7fgGKSNb70wHNSBf7BQMfRNH9IwN2RKf/+wNNRLD/2wP9Q679NwPHQ9T7BQPDRGQBgQLoRL0C2gJTQ9MCLgPMQosB1gOXRJcBKwO1RD8DLAOkRnoBAgSeRqsBHwOKSGwB8gOvSJ0BbgHLRIwDygHzQmEDxQGJREsEZf/OCF3/cwDh/lYA7/7UCGX/zghd/3MA4f5WAO/+1AhG/rEGOwC2Bpn9ogXc/cn/Nv/WAREA0gEeALQAI/+0AAAA0v/Q/9L/0P/S/wAA0v/S/+kIAAD/CN//4wXe//wGAAAZBwAA5wXf/+MF3v/8BgAAGQcAAOcFWwCcBlQAFgfZ/xEH2f+VBlsAnAZUABYH2f8RB9n/lQaN/zwGif8LB43/PAaJ/wsH1f9nCAAAhwjV/2cIAACHCPz+cwj8/nkI/P5zCPz+eQhs/3EIbP9xCAAAHgcAAIsI1f9sCN7/AAcAAB4HAACLCNX/bAje/wAHif8GB2z/bQiJ/wYHbP9tCAAA8QXf//sFAADxBd//+wWN/zkGjf85BmX/3Qhd/9v/Zf/dCF3/2//Q/9L/0v/pCND/fwAAAH8AVgCPBef/jwUAAJr/AADxCAAAfwDS/9sIAADxCNL/2wgAAP8IAf42B04AsAf6/60HC/4oB+/+5Ajv/uQI4f4CAB0A2wEuALQA0P9/AFYAjwWP//8F2f9wBo//+wXZ/3AGj//7Bef/jwUAAH8AXQB3Bo///wVdAHcGAACa/0wA0gE1/9cBIv+0AEIAtABkANwBWQC0AD4AfwTh/38EXQB3Btn/cAbW/5wERACgBI///wVw/48Ej//7BXH/jQQEAEMDQQBDAz4A9QIIAPUCRgBWA/3/VAMCAAMDQwAFA1T/TANN//0CVf9LA07//AIAAJADXP+aA/j/pANb/5sDRACQA0oApwNMANIBEQDSAR0A2wFkANwBNf/XATb/1gEBADYIe/7rB4b+eQdFAHIHZv4vBwAAJQd7/toHSwA5CP7/1ghWANsIxf7bB7f+dAi3/l0IUADTB7f+XQhQANMH0P2qBqT9vQXU/6cGiP+1BQv+5/9y/gAAiP9NBZ3/fgWj/XQFmv0+BZX9dgWG/UIFjP9XBaD/hAV1/5cFkv1I/6v9lQVF/3IFnf8RBZr9DQWS/UgFpv1EBS7//wSx/QMFcP8dBXT/JgUk/y0Fn/1JBar9HwWq/Q//W//zBNT9ygTK/TT/pf2E/7r92gRX/+oE4f0y/939yATY/VX/zv1W/6H9agWX/WwFl/1QBS//TgUL/x4Fr/0Q/6n9KwUh/0cFmf2iBdz9yf+k/b0FiP+1BS4AbgAyAKUAbAClAGwAbgD8/qUA7v5uAC4AbgAyAKUA/P6lAAsAbgBR/6UACwBuADQAAgA0AAIAEAAFABAABQC0/wAA1/6a/83+FgBA/wAA4P7Z/9n/RQAPAEAAbAAAAFr/NwDg/jcAbAAAAA8AQABg/xYAQP8AAFr/mv+0/wAA5v8EAOb/BABa/77/4P6+/9D/fwAAAH8AAAB/AND/fwDQ/9L/0P9/AGIA0gkNAKYJ0P/S/wAA0v8AAH8AAADdCQAA0v8AALIJAACXCgAA4QrH/94Kx/+YCgAAlwoAAOEKx//eCsf/mAoAAB4Lx/8YCwAAHgvH/xgLXAAKC2kA3ApcAAoLaQDcCnAAmQpwAJkK9v+WCvf/5Qq1/+IKsP+RCvb/lgr3/+UKtf/iCrD/kQr3/yMLuP8dC/f/Iwu4/x0Ljv8OC4D/3gqO/w4LgP/eCnb/jQp2/40K7P/ZCe//AQqo//AJyf+g/3n/8gnL/9sJAACc/wAA1AnE//b/xf+1/8T/9v/F/7X/AAD2/wAAs/8AAPb/AACz/wAAIQvH/xwLAAAhC8f/HAvF/zYANAAbC8X/NgA0ABsLAAA5AAAAOQDL/xkKWwApCjEAFgoyAPMJcv8vCsn/JwrH/40KAACNCgAAJQrH/+IKx//iCgAA5AoAAOQK8/9FCqz/OArz/0UKrP84CnL/LwppAFYKNQBQClsAKQppAFYKNQBQCjEAFgo5AJkKOQCZCjcA4Qo3AOEKAAARCgAATgrJ/1IKAAARCgAATgrJ/1IKy/8ZCpsAzggRAdQIHwFWAKMAcwCbAM4IEQHUCB8BVgCjAHMAugGxBiQCyf9nAqIFOwC2BsoA1gHdALQAHgC0ABEA0gEwANL/MADS/y4A6QghAOMFIgD8BiEA4wUiAPwGWwCcBtn/lQbZ/xEHVAAWB1sAnAbZ/5UG2f8RB1QAFgdzADwGdwALB3MAPAZ3AAsHKwBnCCsAZwgEAXkIBAFzCAQBeQgEAXMIlABxCJQAcQgiAAAHKwBsCCIAAAcrAGwIdwAGB5QAbQh3AAYHlABtCCEA+wUhAPsFcwA5BnMAOQabAN0IowDb/5sA3QguAOkIMADS/6MA2/8wAH8A5/+PBVYAjwUuANsILgDbCP8BNgf1ASgH+v+tB04AsAcRAeQIEQHkCB8BAgAdANsBLgC0ADAAfwBWAI8FcQD/Bdn/cAZxAPsF2f9wBnEA+wXn/48FXQB3BnEA/wVdAHcGTADSAUIAtADeALQAywDXAVkAtABkANwB4f9/BD4AfwRdAHcGRACgBNb/nATZ/3AGcQD/BZAAjwSPAI0EcQD7BQQAQwMIAPUCPgD1AkEAQwNGAFYDQwAFAwIAAwP9/1QDrABMA7MA/QKyAPwCqwBLA6QAmgMAAJAD+P+kA0QAkAOlAJsDSgCnAxEA0gFMANIBZADcAR0A2wHLANcBygDWAQEANgiFAesHegF5BwAAJQeaAS8HRQByB4UB2gdLADkIVgDbCP7/1ghJAXQIOwHbB0kBXQhQANMHUADTB0kBXQhcAr0FMAKqBoj/tQXU/6cGjgEAAPUB5/+I/00FZgI+BV0CdAWd/34FegJCBWsCdgWM/1cFbgJI/3X/lwWg/4QFRf9yBVUClQVmAg0Fnf8RBW4CSAVPAgMFLv//BFoCRAVw/x0FdP8mBST/LQVWAg//VgIfBWECSQVb//MENgI0/ywCygRGAtoEWwKE/1f/6gQfAjL/IwLIBCgCVf8yAlb/XwJqBWkCbAVpAlAFL/9OBVECEP8L/x4FVwIrBSH/RwVnAqIFJALJ/1wCvQWI/7UFLgBuAGwAbgBsAKUAMgClABIBbgAEAaUALgBuAAsAbgAEAaUAMgClAAsAbgCvAKUANAACABAABQAQAAUANAACALT/AABA/wAAMwEWACkBmv8gAdn/2f9FAA8AQABsAAAAbAAAACABNwCmADcADwBAAED/AACgABYApgCa/7T/AADm/wQA5v8EAKYAvv8gAb7/MAB/ADAAfwAwANL/DQCmCWIA0gkwAH8AMADS/zkAmAo5AN4KOQCYCjkA3go5ABgLOQAYC2kA3ApcAAoLaQDcClwACgtwAJkKcACZCvb/lgqw/5EKtf/iCvf/5Qr2/5YKsP+RCrX/4gr3/+UKuP8dC/f/Iwu4/x0L9/8jC4D/3gqO/w4LgP/eCo7/Dgt2/40Kdv+NCuz/2Qk3AKD/qP/wCe//AQo1ANsJef/yCTsAtf88APb/OwC1/zwA9v85ABwLOQAcCzQAGws7ADYANAAbCzsANgA1ABkKMgDzCTEAFgpbACkKNwAnCnL/Lwo5AI0KOQDiCjkA4gqs/zgK8/9FCvP/RQqs/zgKcv8vCjUAUAppAFYKWwApCjEAFgo1AFAKaQBWCjkAmQo5AJkKNwDhCjcA4Qo3AFIKNQAZCjcAUgoAAAEAAgAAAAIAAwAIAAkACgAIAAoACwAQABEAEgAQABIAEwAUABEAEAAUABAAFQAWABcAGAAWABgAGQAeAB8AIAAeACAAIQAmACcAHwAmAB8AHgAXACoAKwAXACsAGAAfAC4ALwAfAC8AIAAnADIALgAnAC4AHwA0ADUANgA0ADYANwA8AD0AKgA8ACoAFwBAADQANwBAADcAQQBEADwAFwBEABcAFgBGAEcAEQBGABEAFAABAEwAEQABABEARwBRAFIATABRAEwAUwA1AFEAUwA1AFMANgA9AEYAFAA9ABQAKgAqABQAFQAqABUAKwBXAFgAWQBXAFkAWgAyAAAAAwAyAAMALgA2AFMAAAA2AAAAMgAvAFsARgAvAEYAPQACAAEARwACAEcAXQBbAF0ARwBbAEcARgAhACAAPAAhADwARAAgAC8APQAgAD0APAA3ADYAMgA3ADIAJwBBADcAJwBBACcAJgBTAEwAAQBTAAEAAABhAEEAJgBhACYAYgBjACEARABjAEQAZABkAEQAFgBkABYAZwBoAEAAQQBoAEEAYQBiACYAHgBiAB4AaQBpAB4AIQBpACEAYwBnABYAGQBnABkAbACVAJYAWgCVAFoAWQCXAJgAmQCXAJkAmgCYAJsAVwCYAFcAmQCbAJwAWACbAFgAVwCWAJcAmgCWAJoAWgCcAJUAWQCcAFkAWAACAF0AnQACAJ0AngBbAC8AnwBbAJ8AoAADAAIAngADAJ4AoQAuAAMAoQAuAKEAogAvAC4AogAvAKIAnwBdAFsAoABdAKAAnQCeAJ0AlQCeAJUAnACgAJ8AlwCgAJcAlgChAJ4AnAChAJwAmwCiAKEAmwCiAJsAmACfAKIAmACfAJgAlwCdAKAAlgCdAJYAlQAJAKUApgAJAKYACgClAKcAqAClAKgApgCnAAgACwCnAAsAqACaAFoAqQCaAKkAqgCaAJkACACaAAgApwBaAJoApwBaAKcApQBXAFoApQBXAKUACQCZAFcACQCZAAkACAD9AP4A/wD9AP8AAAERAEwA/QARAP0AEgBMAFIA/gBMAP4A/QATABIABQETAAUBBgESAP0AAAESAAABBQFsAW0BbgFsAW4BbwF0AXUBdgF0AXYBdwEQABMAfAEQAHwBfQF+ARUAEAB+ARAAfQF/ARkAGAB/ARgAgAGDAYQBhQGDAYUBhgGLAYMBhgGLAYYBjAGAARgAKwCAASsAjwGGAYUBkQGGAZEBkgGMAYYBkgGMAZIBlQE0AJcBmAE0AJgBNQCbAYABjwGbAY8BnAFAAJ8BlwFAAJcBNAChAX8BgAGhAYABmwGjAX4BfQGjAX0BpAFvAaQBfQFvAX0BqQFRAKwBqQFRAKkBUgA1AJgBrAE1AKwBUQCcAY8BfgGcAX4BowGPASsAFQCPARUAfgGuAa8BsAGuAbABsQGVAZIBbQGVAW0BbAGYAZUBbAGYAWwBrAGRAZwBowGRAaMBsgFuAbQBpAFuAaQBbwGyAaMBpAGyAaQBtAGEAaEBmwGEAZsBhQGFAZsBnAGFAZwBkQGXAYwBlQGXAZUBmAGfAYsBjAGfAYwBlwGsAWwBbwGsAW8BqQG4AbkBiwG4AYsBnwG6AbsBoQG6AaEBhAG7Ab4BfwG7AX8BoQFoALgBnwFoAJ8BQAC5Ab8BgwG5AYMBiwG/AboBhAG/AYQBgwG+AWwAGQC+ARkAfwFsAGgAGQDqAbABrwHqAa8B6wHsAe0B7gHsAe4B7wHvAe4BrgHvAa4B8AHwAa4BsQHwAbEB8QHrAa8B7QHrAe0B7AHxAbEBsAHxAbAB6gFuAfIB8wFuAfMBtAGyAfQB9QGyAfUBkQFtAfYB8gFtAfIBbgGSAfcB9gGSAfYBbQGRAfUB9wGRAfcBkgG0AfMB9AG0AfQBsgHyAfEB6gHyAeoB8wH0AesB7AH0AewB9QH2AfAB8QH2AfEB8gH3Ae8B8AH3AfAB9gH1AewB7wH1Ae8B9wHzAeoB6wHzAesB9AF3AXYB+gF3AfoB+wH7AfoB/AH7AfwB/QH9AfwBdQH9AXUBdAHtAf4B/wHtAf8BrwHtAf0BdAHtAXQB7gGvAfsB/QGvAf0B7QGuAXcB+wGuAfsBrwHuAXQBdwHuAXcBrgFSAlMC/wBSAv8A/gBSAP4AEwBSABMAEAB9AXwBUgJ9AVICqQGpAVIC/gCpAf4AUgATAAYBWAITAFgCfAF8AVgCUwJ8AVMCUgL+AP8ABgH+AAYBEwABAQIBAwEBAQMBBAECAQcBCAECAQgBAwEJAQEBBAEJAQQBCgELAQwBDQELAQ0BDgEMARMBFAEMARQBDQENARQBFwENARcBGAEOAQ0BGAEOARgBGwEdAR4BHwEdAR8BIAEeASUBJgEeASYBHwEfASYBKQEfASkBKgEgAR8BKgEgASoBLQEvATABMQEvATEBMgEyATEBMwEyATMBNAE1ATIBNAE1ATQBNgElATcBOAElATgBJgE3ATsBPAE3ATwBOAE4ATwBPwE4AT8BQAEmATgBQAEmAUABKQEXARQBQwEXAUMBRAEUARMBRwEUAUcBQwFDAUcBOwFDATsBNwFEAUMBNwFEATcBJQFJAUoBSwFJAUsBTAFMAUsBMAFMATABLwEzAU0BTgEzAU4BNAFNAS0BTwFNAU8BTgFOAU8BUAFOAVABUQE0AU4BUQE0AVEBNgEtASoBUgEtAVIBTwEqASkBQAEqAUABUgFSAUABPwFSAT8BVAFPAVIBVAFPAVQBUAEwAVYBVwEwAVcBMQFWAR0BIAFWASABVwFXASABLQFXAS0BTQExAVcBTQExAU0BMwFKAVsBXAFKAVwBSwFbARsBYQFbAWEBXAFcAWEBHQFcAR0BVgFLAVwBVgFLAVYBMAEbARgBYwEbAWMBYQEYARcBRAEYAUQBYwFjAUQBJQFjASUBHgFhAWMBHgFhAR4BHQFlAWYBZwFlAWcBSQFmAQsBDgFmAQ4BZwFnAQ4BGwFnARsBWwFJAWcBWwFJAVsBSgEEATIBNQEEAS8BMgEDAUwBLwFMAQMBSQEIAWUBSQEEAQMBLwEDAQgBSQFUAlUCVgJUAlYCVwIHAQgBCgEHAQoBCQFXAlYCCAFXAggBBwEJAQoBVQIJAVUCVAILAVkCWgILAVoCDAEMAVoCXQIMAV0CEwFaAl8CYAJaAmACXQJZAmMCXwJZAl8CWgJlAmYCZwJlAmcCaAJoAmcCbQJoAm0CbgJnAnECcgJnAnICbQJmAnUCcQJmAnECZwJ3AngCeQJ3AnkCegJ4AnsCfAJ4AnwCeQI1ATYBewI1AXsCeAJuAm0CfQJuAn0CfgJ+An0CPAF+AjwBOwF9AoECPwF9Aj8BPAFtAnICgQJtAoECfQJgAoMChAJgAoQCXQJdAoQCRwFdAkcBEwGEAn4COwGEAjsBRwGDAm4CfgKDAn4ChAKHAogCiQKHAokCigKIAncCegKIAnoCiQJ8AnsCiwJ8AosCjAKMAosCjQKMAo0CdQKLAlEBUAGLAlABjQJ7AjYBUQF7AlEBiwJ1Ao0CjgJ1Ao4CcQJxAo4CgQJxAoECcgKOAlQBPwGOAj8BgQKNAlABVAGNAlQBjgJ6AnkCkAJ6ApACkQKRApACZgKRAmYCZQKQAowCdQKQAnUCZgJ5AnwCjAJ5AowCkAKKAokClQKKApUClgKWApUCmwKWApsCYwKVApECZQKVAmUCmwKJAnoCkQKJApEClQJjApsCnQJjAp0CXwJfAp0CgwJfAoMCYAKdAmgCbgKdAm4CgwKbAmUCaAKbAmgCnQJlAYcCnwJlAZ8CZgFmAZ8CWQJmAVkCCwGfApYCYwKfAmMCWQKHAooClgKHApYCnwJVAjUBeAJVAngCdwJWAncCiAKIAocCVgIIAYcCZQFVAncCVgIIAWUBCgFWAocCCAEMAA0ADgAMAA4ADwBeAAwADwBeAA8AXwBtAG4AbwBtAG8AcABuAHEAcgBuAHIAbwBxAF4AXwBxAF8AcgANAG0AcAANAHAADgDZANoA2wDZANsA3ADcANsA3QDcAN0A3gDfAOAA4QDfAOEA4gDiAOEA4wDiAOMA5ADlAOYA5wDlAOcA6ADpAOoA6wDpAOsA7ADtAOIA5ADtAOQA7gDmAO8A7QDmAO0A5wDvAN8A4gDvAOIA7QDwAPEA8gDwAPIA8wDxANwA3gDxAN4A8gDlAPQA8QDlAPEA8AD0ANkA3AD0ANwA8QDsAOsA9QDsAPUA9gDqAPcA9QDqAPUA6wD3APgA9gD3APYA9QD4AOkA7AD4AOwA9gD5APoA6QD5AOkA+AD7APkA+AD7APgA9wD8APsA9wD8APcA6gD6APwA6gD6AOoA6QDnAO0A/ADnAPwA+gDtAO4A+wDtAPsA/ADuAOgA+QDuAPkA+wDoAOcA+gDoAPoA+QDuAOQA2QDuANkA9ADoAO4A9ADoAPQA5QDyAN4A3wDyAN8A7wDzAPIA7wDzAO8A5gDwAPMA5gDwAOYA5QDeAN0A4ADeAOAA3wDkAOMA2gDkANoA2QDdANsAbwDdAG8AcgDbANoAcADbAHAAbwDaAOMADgDaAA4AcADjAOEADwDjAA8ADgDhAOAAXwDhAF8ADwDgAN0AcgDgAHIAXwB4AXkBegF4AXoBewG1AbYBeQG1AXkBeAHCAcMBxAHCAcQBxQHFAcQBxgHFAcYBxwHHAcYBtgHHAbYBtQF7AXoBwwF7AcMBwgEuAi8CMAIuAjACMQIvAjICMwIvAjMCMAI0AjUCNgI0AjYCNwI1AjgCOQI1AjkCNgI6AjsCPAI6AjwCPQI+Aj8CQAI+AkACQQJCAkMCOAJCAjgCNQI9AjwCQgI9AkICRAJEAkICNQJEAjUCNAJFAkYCRwJFAkcCSAJIAkcCMgJIAjICLwI6AkUCSAI6AkgCSQJJAkgCLwJJAi8CLgI/AkoCSwI/AksCQAJBAkACSwJBAksCTAJMAksCSgJMAkoCTQJNAkoCPwJNAj8CPgJOAk0CPgJOAj4CTwJQAkwCTQJQAk0CTgJRAkECTAJRAkwCUAJPAj4CQQJPAkECUQI8Ak8CUQI8AlECQgJCAlECUAJCAlACQwJDAlACTgJDAk4COwI7Ak4CTwI7Ak8CPAJDAkkCLgJDAi4COAI7AjoCSQI7AkkCQwJHAkQCNAJHAjQCMgJGAj0CRAJGAkQCRwJFAjoCPQJFAj0CRgIyAjQCNwIyAjcCMwI4Ai4CMQI4AjECOQIzAsYBxAEzAsQBMAIwAsQBwwEwAsMBMQIxAsMBegExAnoBOQI5AnoBeQE5AnkBNgI2AnkBtgE2ArYBNwI3ArYBxgE3AsYBMwKrAKwArQCrAK0ArgCuAK0ArwCuAK8AsACxALIAswCxALMAtAC0ALMAtQC0ALUAtgCuALAAtwCuALcAuAC5ALoAuwC5ALsAvACrAK4AuACrALgAvQCxALQAuQCxALkAvgC/AMAAwQC/AMEAwgDDALwAxADDAMQAxQC4ALcAxgC4AMYAxwC+ALkAvAC+ALwAwwC9ALgAxwC9AMcAyADJAMUAxADJAMQAygDIAMcAywDIAMsAyQC8ALsAygC8AMoAxADHAMYAzADHAMwAywC7AMgAyQC7AMkAygDLAMwAxQDLAMUAyQC6AL0AyAC6AMgAuwC3AL4AwwC3AMMAxgDGAMMAxQDGAMUAzACwALEAvgCwAL4AtwC2AKsAvQC2AL0AugCwAK8AsgCwALIAsQC2ALUArAC2AKwAqwDNAM4AtADNALQAtgDPANAAugDPALoAuQDQAM0AtgDQALYAugDOAM8AuQDOALkAtADBANEA0gDBANIAwgDTAL8AwgDTAMIA0gDUANMA0gDUANIA0QDAANQA0QDAANEAwQDOAM0A1ADOANQAwADNANAA0wDNANMA1ADQAM8AvwDQAL8A0wDPAM4AwADPAMAAvwDVAK0A1gDVALIArwDXALIA1QDXALUAswDYAKwAtQDWAKwA2ADVAK8ArQDXALMAsgDXANgAtQDWAK0ArAAAAgECAgIAAgICAwIBAgQCBQIBAgUCAgIGAgcCCAIGAggCCQIHAgoCCwIHAgsCCAIBAgwCDQIBAg0CBAIOAg8CEAIOAhACEQIAAhICDAIAAgwCAQIGAhMCDgIGAg4CBwIUAhUCFgIUAhYCFwIYAhkCGgIYAhoCDwIMAhsCHAIMAhwCDQITAhgCDwITAg8CDgISAh0CGwISAhsCDAIeAh8CGgIeAhoCGQIdAh4CIAIdAiACGwIPAhoCHwIPAh8CEAIbAiACIQIbAiECHAIQAh8CHgIQAh4CHQIgAh4CGQIgAhkCIQIRAhACHQIRAh0CEgINAhwCGAINAhgCEwIcAiECGQIcAhkCGAIEAg0CEwIEAhMCBgIKAhECEgIKAhICAAIEAgYCCQIEAgkCBQIKAgACAwIKAgMCCwIiAgoCBwIiAgcCIwIkAg4CEQIkAhECJQIlAhECCgIlAgoCIgIjAgcCDgIjAg4CJAIWAhUCJgIWAiYCJwIoAiYCFQIoAhUCFAIpAicCJgIpAiYCKAIXAhYCJwIXAicCKQIjAhcCKQIjAikCIgIiAikCKAIiAigCJQIlAigCFAIlAhQCJAIkAhQCFwIkAhcCIwIqAisCAgIqAgUCCQIsAioCCQIsAggCCwItAgsCAwIrAi0CAwIqAgICBQIsAgkCCAIsAgsCLQIrAgMCAgIPARABEQEPAREBEgEQARUBFgEQARYBEQERARYBGQERARkBGgESAREBGgESARoBHAEhASIBIwEhASMBJAEiAScBKAEiASgBIwEjASgBKwEjASsBLAEkASMBLAEkASwBLgEnATkBOgEnAToBKAE5AT0BPgE5AT4BOgE6AT4BQQE6AUEBQgEoAToBQgEoAUIBKwEZARYBRQEZAUUBRgEWARUBSAEWAUgBRQFFAUgBPQFFAT0BOQFGAUUBOQFGATkBJwEsASsBQgEsAUIBUwFTAUIBQQFTAUEBVQFYASEBJAFYASQBWQFZASQBLgFZAS4BWgFdAV4BXwFdAV8BYAFeARwBYgFeAWIBXwFfAWIBIQFfASEBWAEcARoBZAEcAWQBYgEaARkBRgEaAUYBZAFkAUYBJwFkAScBIgFiAWQBIgFiASIBIQFoAWkBagFoAWoBawFpAQ8BEgFpARIBagFqARIBHAFqARwBXgFrAWoBXgFrAV4BXQEPAVsCXAIPAVwCEAEQAVwCXgIQAV4CFQFcAmECYgJcAmICXgJbAmQCYQJbAmECXAJpAmoCawJpAmsCbAJsAmsCbwJsAm8CcAJrAnMCdAJrAnQCbwJqAnYCcwJqAnMCawJwAm8CfwJwAn8CgAKAAn8CPgGAAj4BPQF/AoICQQF/AkEBPgFvAnQCggJvAoICfwJiAoUChgJiAoYCXgJeAoYCSAFeAkgBFQGGAoACPQGGAj0BSAGFAnACgAKFAoAChgJzAo8CggJzAoICdAKPAlUBQQGPAkEBggKSApMCagKSAmoCaQKTApQCdgKTAnYCagKXApgCmQKXApkCmgKaApkCnAKaApwCZAKZApICaQKZAmkCnAJkApwCngJkAp4CYQJhAp4ChQJhAoUCYgKeAmwCcAKeAnAChQKcAmkCbAKcAmwCngJoAaACoQJoAaECaQFpAaECWwJpAVsCDwGhApoCZAKhAmQCWwKgApcCmgKgApoCoQIEAAUABgAEAAYABwAaABsAHAAaABwAHQAiACMAJAAiACQAJQAoACkAIwAoACMAIgAbACwALQAbAC0AHAAjADAAMQAjADEAJAApADMAMAApADAAIwA4ADkAOgA4ADoAOwA+AD8ALAA+ACwAGwBCADgAOwBCADsAQwBFAD4AGwBFABsAGgBIAEkASgBIAEoASwA5AFQAVQA5AFUAOgA/AEgASwA/AEsALAAsAEsAVgAsAFYALQAzAAQABwAzAAcAMAA6AFUABAA6AAQAMwAxAFwASAAxAEgAPwAlACQAPgAlAD4ARQAkADEAPwAkAD8APgA7ADoAMwA7ADMAKQBDADsAKQBDACkAKABVAGAABQBVAAUABABlACUARQBlAEUAZgBqACgAIgBqACIAawBrACIAJQBrACUAZQAwAAcAowAwAKMApABwAXEBcgFwAXIBcwGBAR0AHACBARwAggGHAYgBiQGHAYkBigGNAYcBigGNAYoBjgGCARwALQCCAS0AkAGKAYkBkwGKAZMBlAGOAYoBlAGOAZQBlgE4AJkBmgE4AJoBOQCdAYIBkAGdAZABngFCAKABmQFCAJkBOACiAYEBggGiAYIBnQGlAaYBpwGlAacBqAE5AJoBrQE5AK0BVACeAZABpgGeAaYBpQGQAS0AVgCQAVYApgGWAZQBcQGWAXEBcAGaAZYBcAGaAXABrQGTAZ4BpQGTAaUBswGIAaIBnQGIAZ0BiQGJAZ0BngGJAZ4BkwGZAY4BlgGZAZYBmgGgAY0BjgGgAY4BmQGtAXABcwGtAXMBtwG8Ab0BogG8AaIBiAHAAcEBhwHAAYcBjQHBAbwBiAHBAYgBhwGUAfgB+QGUAfkBcQFNAE4ATwBNAE8AUABPAE4AcwBPAHMAdAB1AHYAdwB1AHcAeAB5AHUAeAB5AHgAegBOAHkAegBOAHoAcwB2AHsAfAB2AHwAdwB7AE8AdAB7AHQAfAB9AH4AfwB9AH8AgACBAIIAgwCBAIMAhACFAIEAhACFAIQAhgB+AIUAhgB+AIYAfwCCAIcAiACCAIgAgwCHAH0AgACHAIAAiAB8AHQAiQB8AIkAigB3AHwAigB3AIoAiwBzAHoAjABzAIwAjQB6AHgAjgB6AI4AjAB4AHcAiwB4AIsAjgB0AHMAjQB0AI0AiQCKAIkAfQCKAH0AhwCLAIoAhwCLAIcAggCNAIwAhQCNAIUAfgCMAI4AgQCMAIEAhQCOAIsAggCOAIIAgQCJAI0AfgCJAH4AfQCAAH8AjwCAAI8AkACEAIMAkQCEAJEAkgCGAIQAkgCGAJIAkwB/AIYAkwB/AJMAjwCDAIgAlACDAJQAkQCIAIAAkACIAJAAlABNAFAAqgFNAKoBqwGqAcgByQGqAckBqwHKAcsBzAHKAcwBzQHOAc8BywHOAcsBygGrAckBzwGrAc8BzgHNAcwB0AHNAdAB0QHRAdAByAHRAcgBqgHSAdMB1AHSAdQB1QHWAdcB2AHWAdgB2QHaAdsB1wHaAdcB1gHVAdQB2wHVAdsB2gHZAdgB3AHZAdwB3QHdAdwB0wHdAdMB0gHQAd4B3wHQAd8ByAHMAeAB3gHMAd4B0AHJAeEB4gHJAeIBzwHPAeIB4wHPAeMBywHLAeMB4AHLAeABzAHIAd8B4QHIAeEByQHeAd0B0gHeAdIB3wHgAdkB3QHgAd0B3gHhAdUB2gHhAdoB4gHiAdoB1gHiAdYB4wHjAdYB2QHjAdkB4AHfAdIB1QHfAdUB4QHTAeQB5QHTAeUB1AHXAeYB5wHXAecB2AHbAegB5gHbAeYB1wHUAeUB6AHUAegB2wHYAecB6QHYAekB3AHcAekB5AHcAeQB0wHWD3fYZUK5WjfSDXbWD3fYZUK5WjfSDXZQx1CgAFSo7VlKskT79oJs8L9rB7z3D4IAd9Puc80AfwAAfwDhOpMAP5LuxJLx9oIA9oHxyY/uxJLx9oIA9oHxyY+WBEWU90KL9dCK+NGWBEWU90KL9dCK+NHWCXjZ/3nWCXjZ/3noEIQAKIjoEIQAKIj20Xba6Yn20Xba6YnT7nXT7nUA9X8A+H/78H73B34A9X8A+H/78H73B36++JTAC5O++JTAC5MA03fx5XsA03fx5XvA75TA75TPKZLZZb7PKZLZZb7uc83hOpPucjb9nlFl0z9t1c7SoLsAJHoAdTDwGHwAJHrwGHwAP5K2CWeaMjmaLcLETK7IIJLIIJK4XM2R/8KM/8zucjZl0z/b6XeMAczS4Y6MAczS4Y5t1c79nlGUCELb6XeUCELSoLty9TYOAH4LG3xzISuUBkKQ6Ddw8jtx8MmUCEKMAcySAcGQBD3b6XcD+X/S4Y4G84Ju6MZr6UBv9D1u78OU+0KT+r+UAL2TB0AE9H4IAX8F8IIC9YJv5sgE6oOS98EE939r60GU/UNy9TZs8L+R/8KUBkIOAH779oKXKsfeC4ZN0qZj2ERP3F1rD732BX6YKD2cNMadMT9P1afiC4X8+39bzEf8+39bzEe4MaS8JJto87hc2LIAfwAAfwB99hFwxPw8yWFB2ma19GWz7WODFwaGIwmrOra4S7dJDplQPrSrw0g822q0EZtCH5hWObW66Zl5Fh6F5u6azjjHOJ3KC469mOSUx97Q6oy4pM69q0NC22Z1JCFWqd5N+ZtFpzrLkiUISpn+R5bGOJ5mRN5eBapElfpF1GFqN9ao7VlKskS8JJtc2LJ/CgB8HQRTM1FaB1m6E2ipF1qFIAGDEPGyMKijP8VSGaJlLMBksvuVu/yTvv5mtf6WugW3ZuvETa+pxrixXNpWVNeJLQNTv0dVDl2wHl6nxkZ9FAI8S61XxLpLY+ZlswBksgGVuwFOXt2+aN8AfwAAfwDoa0DUbDHRb9jUbDGcDU2D++jRb9jmcMnoa0C9A2zmcMmvKacA/38AKXjQJHDM/3QA/38AKXjQJHDM/3QAVl3VUFgAVl3VUFipPUaeGk2pPUaeGk2b/U2b/U2B/QGDFgCGFeWE/+aB/QGDFgCGFeWE/+aaSwGdSeGaSwGdSeGoPrycG7aoPrycG7aYBLeYBLeH2gqWvRKUvve+luacy8fIsK8AiNYAqKXQdQLScNjQdQLScNgAfwIAd9QAfwIAd9QAWaXVU6oAWaXVU6rSbiydSCLSbiydSCIAdjAAdjDEymKnxEScvSeH3xKX8brJ74/JCo4ADYIA7IPPJ5LPJ5IALYkALYmD6AWE7OyD6AWE7OyX8bqe4kuH5x6nxESe4kuH5x6cvSeE/RyE/RyGFRyGFRzyznQA1XjO2m7yznQA1XjO2m7EymIqD3cuDXZHWjcoZUIqD3cuDXZHWjcoZUKwx1C2skRY7VlgAFQF9oIJD4KVB7yU8L8AfwASc80fOpMSxJIP9oISxJIP9oJqBEV2+NF19dBs90JqBEV2+NF19dBs90IqCXgn/3kqCXgn/3kYEIQYEIQm6YkK0XYm6YkK0XYt7nUt7nUJB34F8H4JB34F8H5C+JRAC5NC+JRAC5MP5XsP5XtA75RA75QxKZInZb4xKZIfOpMSc80nZb4ScjaT1c6b0z8QGHwQGHxKCWc8TK5mLcJmMjk4IJI4IJJIXM1v/8J0/8wScjab0z8l6Xd0Acwu4Y50Acwu4Y6T1c5sCEIl6XdsCEKO9TaNISv1G3zyAH5w6DdsBkKP8MmQ8jtsCEJwBD1uAcF0Acwl6Xf9+X/684Iu4Y6S6MaS78OR9D2V6UBs+0JtB0BsAL1t+r/89H74AX/+9YL78IL86oOR5shu98GV60H8939s/UOU8L+O9TZsBkJv/8LyAH4F9oJpKsciC4az0qaVD72x3F2d2EQKBX5oKD1jMT9kNMYeC4Wx1acE+3+lzEelzEcE+39EJJtIMaSk2LKY87gAfwAAfwCD9hG/2mbEyWGQxPxN7WNL9GV9FwZIS7dVOrZ6IwmwPrS3DpnE22pVw0hMEZtG6ZmqObW+H5iHFh575u5mzjhDmOQ2C445OJ1sx95IpM4w6oy+22ZDq0OLJCGqqd6z+Zu7pzo1kiX4SpkCR5Y6OJ6aRN68lfqiBaq71GGWN9ZY7Vm2skREJJuk2LKBCgCmB1mtM1GEHQRXF1pGE2h7IAFdP8VOMKh9EPGbLMCuGaKcsvuatf5tvv5ru/xqugVXxrg8Ta9JZutPXNqqVNd3LQOtv0dZxkZQHl6rDl2DFAKpxLrES621Y+abswCcsgFruwGyXt1CaN8AfwAsbDEvb9h9++hkDU0sbDEvb9g0/3QwJHA0/3QwJHArUFgrUFhiGk1XPUZiGk1XPUZl/U1l/U1//QF8/+Z6FeV9FgB//QF8/+Z6FeV9FgBjSeFmSwFjSeFmSwFkG7ZYPrxkG7ZYPrxoBLdoBLd52gpCluZsvvdqvRI4sK9ky8cucNgwdQIucNgwdQIrU6orU6pjSCIubixjSCIubiw8ymJ53xJkvSdZxEQ3749p8bo3Co4xJ5IxJ5J87Ox96AV96AV87Oxp8bp55x5i4ktZxERkvSd55x5i4kt8/Rx8/Rx6FRx6FRwy2m48ymIy2m4AAQIDAAECAwYAAgEABgIBAAECAwABAgMGAAIBAAYCAQYIAAIIBgIACAACAQgAAgEEAAIBBAACAQQAAgEEAAIBAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAYCAQYAAgEABgIBBgACAQABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwAGAQIAAQIDAAYBAgABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMGCAIABggCAAYAAgEGCAIABgACAQYAAgEGAAIBBAACAQQAAgEAAQIDAAECAwACAQMAAQIDAAIBAwABAgMAAgEDAAECAwABAgMAAQIDAAIBAwABAgMAAQIDBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBAgABAwIAAQMAAQIDAAECAwIAAQMCAAEDAAIBAwIAAQMAAgEDAgABAwIEAQACBAEABAIBAAQCAQACBAEAAgQBAAQCAQACBAEAAgQBAAQCAQACBAEABAIBAAIEAQACBAEAAgQBAAIEAQACBAEAAgQBAAQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQYAAgEGAAIBBgACAQYAAgEABggCBgAIAgAGAgEGAAIBBgACAQYAAgEGAAIBBgACAQAGAgEABgIBAAYCAQAGAgEIBgIACAACAQgGAgAIAAIBBggCAAYACAIIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBCAACAQgAAgEIAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBBAACAQQAAgEEAAIBAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwABAgMAAQIDAQACAwEAAgMAAQIDAAECAwEAAgMBAAIDAAECAwEAAgMBAAIDAQACAwEAAgMBAAIDAAECAwEAAgMAAQIDAAECAwEAAgMBAAIDAAECAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMAAQIDAQACAwEAAgMAAQIDAQACAwEAAgMAAQIDAAECAwAHAgEHAAIBAAECAwABAgMABwIBBwACAQABAgMHCQACCQACAQkAAgEJBwIABQACAQUAAgEFAAIBBQACAQABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwcAAgEABwIBBwACAQAHAgEAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAAECAwABAgMABwECAAECAwABAgMAAQIDAAcBAgABAgMAAQIDAAECAwABAgMAAQIDBwkCAAcJAgAHAAIBBwkCAAcAAgEHAAIBBwACAQUAAgEFAAIBAAECAwABAgMAAwECAAECAwADAQIAAQIDAAMBAgABAgMAAQIDAAMBAgABAgMFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEDAAECAwABAgABAgMDAAECAwABAgABAgMAAwECAwABAgMAAQIAAwECAwUBAAUDAQAFAwEAAwUBAAMFAQADBQEABQMBAAMFAQADBQEABQMBAAUDAQADBQEAAwUBAAMFAQADBQEAAwUBAAMFAQADBQEABQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBwACAQcAAgEHAAIBBwAJAgAHCQIHAAIBAAcCAQcAAgEHAAIBBwACAQcAAgEHAAIBAAcCAQAHAgEABwIBAAcCAQkAAgEJBwIACQACAQkHAgAHAAkCBwkCAAkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEJAAIBCQACAQkAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEFAAIBBQACAQUAAgEAAQIDAAECAwABAgMAAQIDAAECAwABAgMAAQIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwABAgMAAQIDAAECAwABAgMAAQIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwABAgMBAAIDAQACAwABAgMAAQIDAAECAwEAAgMBAAIDAQACAwABAgMBAAIDAQACAwABAgMAAQIDAQACAwEAAgMAAQIDAQACAwEAAgMBAAIDAQACAwEAAgMBAAIDAQACAwEAAgMAAQIDAQACA/8AAAD0CwAAnmEAAME+AAD/AAAA9AsAAJ5hAADBPgAAamksAIB/AAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAC3SAAA6xQAALdIAADrFAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA6g0IAP8AAADqDQgA/wAAAP8AAAD0CwAA/wAAAP8AAAD/AAAA/wAAAP8AAADzDAAA/wAAAP8AAAD/AAAA/wAAAKxTAAD1CgAA/wAAAOQbAAD/AAAA/wAAAP8AAAD/AAAA/wAAAPQLAAD/AAAA8wwAAP8AAADsEwAA/wAAAOwTAAD/AAAA/wAAAP8AAADzDAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAADzDAAA/wAAAOwTAAD/AAAAol0AAKBfAAC1SgAA6xQAAKZZAACnWAAAinUAAIN8AACjXAAAjHMAAKtUAADaJQAA8Q4AAPcIAADmGQAA2yQAAN8gAADaJQAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA9wgAAP8AAAD/AAAAkG8AAJhSFQDtCggAg3wAAKlWAAD2CQAAkm0AAPYJAAD/AAAAqVYAALBPAACpVgAAsE8AAKxTAAD/AAAAgX4AAP8AAADkGwAA7QoIAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD0CwAA8wwAAPMMAAD0CwAA/wAAAPQLAADQLwAA2yQAAP8AAAD/AAAA8wwAALBPAAD/AAAAhXoAALRLAADjHAAA4R4AALZJAAC0SwAA4xwAAOEeAAC2SQAA/wAAAP8AAAD/AAAA/wAAAPQLAADjHAAA9AsAAOMcAAC/QAAAv0AAANgnAADxDgAA5xgAAMA/AADYJwAA8Q4AAOcYAADAPwAA/wAAAPcIAAD/AAAA9wgAAO4RAADWKQAA7hEAANYpAACeYQAAnmEAAJVqAACIdwAAwT4AANMsAADQLwAA2yQAANYpAADeIQAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD1CgAA8g0AAPUKAADyDQAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAAhXoAAIB/AACGeQAAm2QAAK9QAAC+QQAAjnEAAIp1AADBPgAA0S4AANEuAADSLQAA0i0AAKVaAACJdgAApVoAAIl2AACvUAAAlWoAAKZZAACAfwAAlWoAAKZZAACGeQAA0S4AANEuAADsEwAA7BMAAIR7AACHeAAAinUAAIR7AACHeAAAinUAAIV6AAD/AAAAwT4AAJ5hAAD0CwAA/wAAAME+AACeYQAA9AsAAGppLAD/AAAA/wAAAIB/AAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA6xQAALdIAADrFAAAt0gAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAOoNCAD/AAAA/wAAAP8AAADqDQgA9AsAAP8AAAD/AAAA/wAAAP8AAACsUwAA5BsAAP8AAAD1CgAA/wAAAP8AAAD/AAAA/wAAAP8AAAD0CwAA/wAAAPMMAAD/AAAA7BMAAP8AAADsEwAA/wAAAP8AAADzDAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAPMMAAD/AAAA/wAAAOwTAACiXQAA6xQAALVKAACgXwAAplkAAIN8AACKdQAAp1gAAKNcAACMcwAA2iUAAKtUAAD3CAAA8Q4AAOYZAADfIAAA2yQAANolAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD3CAAA/wAAAP8AAADtCggAmFIVAJBvAACDfAAAqVYAAJJtAAD2CQAA/wAAAPYJAACpVgAAsE8AALBPAACpVgAA/wAAAKxTAAD/AAAAgX4AAO0KCADkGwAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAP8AAAD/AAAA/wAAAPQLAAD0CwAA/wAAANskAADQLwAA9AsAAP8AAAC2SQAA4R4AALZJAADhHgAA/wAAAP8AAADjHAAA9AsAAOMcAAD0CwAAv0AAAL9AAADYJwAAwD8AAOcYAADxDgAA2CcAAMA/AADnGAAA8Q4AAPcIAAD/AAAA9wgAAP8AAADWKQAA7hEAANYpAADuEQAAnmEAAJ5hAACVagAA0ywAAME+AACIdwAA2yQAANAvAAD/AAAA/wAAAP8AAAD/AAAA8g0AAPINAAD/AAAA/wAAAP8AAAD/AAAAhXoAAJtkAACGeQAAgH8AAL5BAACvUAAAjnEAANEuAADRLgAAiXYAAKVaAAClWgAAiXYAAK9QAACmWQAAlWoAAIB/AACGeQAAplkAAJVqAADRLgAA0S4AAOwTAADsEwAAinUAAIV6AACKdQAA"};
var HGEO=null;
function hGeo(){
  if(HGEO)return HGEO;
  var s=atob(HMD.b64),n=s.length,u=new Uint8Array(n),i;for(i=0;i<n;i++)u[i]=s.charCodeAt(i);
  var nv=HMD.nv,ni=HMD.ni,o=0,B=u.buffer;
  var pi=new Int16Array(B,o,nv*3);o+=nv*6;var ui=new Int16Array(B,o,nv*2);o+=nv*4;
  var ii=new Uint16Array(B,o,ni);o+=ni*2;var n8=new Int8Array(B,o,nv*3);o+=nv*3;
  var si=u.subarray(o,o+nv*4);o+=nv*4;var sw=u.subarray(o,o+nv*4);
  var P=new Float32Array(nv*3),U=new Float32Array(nv*2),N=new Float32Array(nv*3),SI=new Uint16Array(nv*4),SW=new Float32Array(nv*4);
  for(i=0;i<nv*3;i++){P[i]=pi[i]/10000;N[i]=n8[i]/127;}
  for(i=0;i<nv*2;i++)U[i]=ui[i]/1000;
  for(i=0;i<nv*4;i++){SI[i]=si[i];SW[i]=sw[i]/255;}
  var g=new THREE.BufferGeometry();
  g.setAttribute('position',new THREE.BufferAttribute(P,3));g.setAttribute('normal',new THREE.BufferAttribute(N,3));g.setAttribute('uv',new THREE.BufferAttribute(U,2));
  g.setAttribute('skinIndex',new THREE.Uint16BufferAttribute(SI,4));g.setAttribute('skinWeight',new THREE.Float32BufferAttribute(SW,4));
  g.setIndex(new THREE.BufferAttribute(new Uint16Array(ii),1));
  HMD.groups.forEach(function(q){g.addGroup(q[1],q[2],q[0]);});
  return (HGEO=g);
}
var HX=.095,HHIP=.98,HKNEE=.55,HANK=.12,HSX=.17,HSY=1.56,HHX=.41,HHY=.88,HAL=Math.hypot(HHX-HSX,HSY-HHY),HUE=.43,HPHI=Math.asin((HHX-HSX)/HAL);
// mats: [0 farda,1 pele,2 botas,3 luvas,4 capacete/cabelo,5 colete,6 calca]
function mkHuman(mats,bulk){
  var g=new THREE.Group();
  function bn(par,x,y,z,rz){var b=new THREE.Bone();b.position.set(x,y,z);if(rz)b.rotation.z=rz;par.add(b);return b;}
  var body=bn(g,0,0,0),up=bn(body,0,0,0);
  function leg(s){var L=bn(body,s*HX,(HHIP+HANK)/2,0),hip=bn(L,0,HHIP-(HHIP+HANK)/2,0),kn=bn(hip,0,HKNEE-HHIP,0);return [L,hip,kn];}
  function arm(s){var A=bn(up,s*(HSX+HHX)/2,(HSY+HHY)/2,0,s*HPHI),sh=bn(A,0,HAL/2,0),el=bn(sh,0,-HUE,0);return [A,sh,el];}
  var l1=leg(-1),l2=leg(1),a1=arm(-1),a2=arm(1);
  var to=bn(up,0,1.27,0),hd=bn(up,0,1.8,0),gn=new THREE.Group();gn.position.set(.12,1.32,-.3);up.add(gn);
  var bones=[to,hd,l1[1],l2[1],l1[2],l2[2],a1[1],a2[1],a1[2],a2[2]];
  var mesh=new THREE.SkinnedMesh(hGeo(),mats);mesh.frustumCulled=false;g.add(mesh);
  var ew=new THREE.BoxGeometry(.04,.026,.01),eg=new THREE.BoxGeometry(.018,.018,.01),k,m;
  for(k=-1;k<=1;k+=2){m=new THREE.Mesh(ew,eyeW);m.position.set(k*.032,.02,-.117);hd.add(m);m=new THREE.Mesh(eg,eyeB);m.position.set(k*.032,.02,-.123);hd.add(m);}
  g.updateMatrixWorld(true);
  mesh.bind(new THREE.Skeleton(bones));
  if(bulk){var B=bulk;to.scale.set(1+.26*B,1,1+.16*B);
    [a1,a2].forEach(function(q){q[1].scale.set(1+.45*B,1,1+.45*B);q[2].scale.set(1-.13*B,1,1-.13*B);});
    [l1,l2].forEach(function(q){q[1].scale.set(1+.32*B,1,1+.32*B);q[2].scale.set(1-.1*B,1,1-.1*B);});}
  return {g:g,body:body,up:up,L:[l1[0],l2[0]],hip:[l1[1],l2[1]],kn:[l1[2],l2[2]],A:[a1[0],a2[0]],sh:[a1[1],a2[1]],el:[a1[2],a2[2]],to:to,hd:hd,gn:gn,mesh:mesh};
}
function mkEnemyOld(x,z){
  var sk=function(o){o.skinning=true;return new THREE.MeshLambertMaterial(o);};
  var mC=sk({color:0x24407a}),mS=sk({color:0xd9a77c}),mB=sk({color:0x1b1a18}),mG=sk({color:0x26262a}),mH=sk({color:0x15264f}),mV=sk({color:0x2b2f36});
  var mats=[mC,mS,mB,mG,mH,mV,mC],uq=[mC,mS,mB,mG,mH,mV];
  var bm={color:{setHex:function(h){mC.color.setHex(h);}},emissive:{setHex:function(h){for(var q=0;q<uq.length;q++)uq[q].emissive.setHex(h);}}},hm=bm;
  var H=mkHuman(mats,1),g=H.g;g.rotation.order='YXZ';
  function eb(w,h,d,m,px,py,pz,par){var b=new THREE.Mesh(new THREE.BoxGeometry(w,h,d),m);b.position.set(px,py,pz);(par||g).add(b);return b;}
  var body=H.body,up=H.up,l1=[H.L[0],H.hip[0],H.kn[0]],l2=[H.L[1],H.hip[1],H.kn[1]],a1=[H.A[0],H.sh[0],H.el[0]],a2=[H.A[1],H.sh[1],H.el[1]],to=H.to,hd=H.hd,gn=H.gn;
  for(var pi=-1;pi<=1;pi++)eb(.06,.08,.04,vestM,pi*.075,.03,-.125,to);
  eb(.24,.26,.07,vestM,0,.06,.135,to);
  eb(.07,.1,.45,gM,0,0,0,gn);eb(.04,.04,.5,gM,0,.02,-.45,gn);eb(.06,.13,.3,woodM,0,-.02,.35,gn);eb(.05,.16,.08,gM,0,-.12,-.05,gn);eb(.07,.07,.28,woodM,0,0,-.3,gn);
  a1[1].rotation.set(.904,0,.608);a1[2].rotation.x=.804;a2[1].rotation.set(.198,0,-.43);a2[2].rotation.x=1.802;
  var cone=new THREE.Mesh(cg,coneI);cone.position.y=.3;g.add(cone);
  var yaw=Math.random()*6.28;
  g.position.set(x,gh(x,z),z);g.rotation.y=yaw;scene.add(g);
  var e={g:g,bm:bm,hm:hm,cone:cone,parts:{lL:l1[0],lR:l2[0],to:to,aL:a1[0],aR:a2[0],gn:gn,hd:hd},an:{body:body,up:up,hL:l1[1],hR:l2[1],kL:l1[2],kR:l2[2],sL:a1[1],sR:a2[1],eL:a1[2],eR:a2[2]},ms:0,ph:Math.random()*6,cr:0,x:x,z:z,yaw:yaw,hp:4,state:'patrol',alert:false,wait:Math.random()*2,look:yaw,tx:x,tz:z,pt:0,lost:0,lx:x,lz:z,cool:1+Math.random(),fl:0,dead:false,t:0,rm:0,mode:'',mt:0,dcd:0,hideT:0,pk:0,peeks:0,side:1,cv:null,cvk:null,reloc:null,reCover:0,vx:0,vz:0};
  newTarget(e);applyType(e);e.hp0=e.hp;e.ammo=wt(e).mag-(Math.random()*4|0);e.bs=1;e.rl=0;e.rl0=1;e.aim=0;e.rt=0;e.stg=0;e.duck=0;e.lt=0;e.sn=false;e.bf=0;e.crw=0;e.bEnd=0;e.sdT=1;e.role='';e.tk=0;e.tkc=0;e.rtr=0;e.healed=0;e.fw=null;enemies.push(e);
}
// ===== MODELO CJ NOS POLICIAIS / SOLDADOS (mesmas animações do jogador) =====
function swapBodyCJ(e){
  var A=CJ.make({v:e.type,tone:(Math.random()<.35?0:1+(Math.random()*3|0))}),g=A.av,old=e.g,ms=A.ms;
  g.position.copy(old.position);g.rotation.set(0,e.yaw,0);
  scene.remove(old);scene.add(g);g.add(e.cone);
  e.g=g;e.cj=A.cj;e.cms=ms;e.parts={gn:A.gn};e.an={};
  e.bm={color:{setHex:function(){}},emissive:{setHex:function(h){for(var q=0;q<ms.length;q++)if(ms[q].emissive)ms[q].emissive.setHex(h);}}};e.hm=e.bm;
}
function mkEnemy(x,z){
  mkEnemyOld(x,z);
  if(!(window.CJ&&CJ.ready))return;
  try{swapBodyCJ(enemies[enemies.length-1]);}catch(err){console.error('CJ inimigo',err);}
}
function cjE(e,dt,ov){
  var al=e.state==='chase',pit=0,o,k;
  if(al&&!P.dead&&!e.dead){var dd=Math.hypot(P.x-e.x,P.z-e.z)||1;pit=Math.max(-.6,Math.min(.6,Math.atan2((vm==='foot'?P.gy+1.3:P.gy+1)-(e.g.position.y+1.45),dd)));}
  o={yaw:e.yaw,look:pit,aimOn:al&&e.mode!=='hide',hold:true,crouch:!!e.crw,dead:!!e.dead,air:false,keepY:1,face:1,mz:-.65,mel:false,
     rl:(e.rl>0&&e.rl0)?1-e.rl/e.rl0:-1,swing:-1,hit:(e.stg>0&&e.stg0)?Math.min(1,1-e.stg/e.stg0):-1};
  if(ov)for(k in ov)o[k]=ov[k];
  if(e.cjErr)return;
  try{e.cj.upd(dt,o);}catch(er){e.cjErr=1;console.error('CJ upd',er);}
}

function animE(e,dt,sp){
  if(e.cj){cjE(e,dt);return;}
  var a=e.an,cr;e.ms+=((sp?1:0)-e.ms)*Math.min(1,dt*8);e.cr+=((e.crw?1:0)-e.cr)*Math.min(1,dt*6);cr=e.cr;
  e.ph+=dt*(sp>5?13:9)*e.ms;var s=Math.sin(e.ph),c=Math.cos(e.ph),A=(sp>5?.9:.6)*e.ms;
  a.hL.rotation.x=s*A+1.2*cr;a.hR.rotation.x=-s*A+1.2*cr;
  a.kL.rotation.x=-Math.max(0,c)*e.ms-2.08*cr;a.kR.rotation.x=-Math.max(0,-c)*e.ms-2.08*cr;
  // recarga: arma desce enquanto troca o carregador
  var rw=e.rl>0?Math.sin(Math.min(1,1-e.rl/(e.rl0||1))*Math.PI):0,gnn=e.parts.gn;
  gnn.position.y=1.32-.3*rw;gnn.rotation.x=.85*rw;
  // tropeço ao ser atingido: tronco joga pra trás
  var sg=e.stg>0?Math.min(1,e.stg/.3):0;
  a.body.position.y=-.43*cr+Math.abs(s)*.05*e.ms;a.up.rotation.x=-.12*cr-.05*e.ms-.38*sg;
}
// === RAGDOLL (verlet) ===
var RL=[[-.1,.98,0],[.1,.98,0],[-.2,1.56,0],[.2,1.56,0],[0,1.68,0],[0,1.8,0],[-.1,.12,0],[.1,.12,0],[-.4,.88,-.05],[.4,.88,-.05]];
var RR=[.12,.12,.12,.12,.1,.14,.07,.07,.08,.08],RW=[1,1,1,1,1,1.4,1.6,1.6,1.6,1.6];
var RS=[[0,1],[2,3],[0,2],[1,3],[0,3],[1,2],[4,2],[4,3],[4,0],[4,1],[4,5],[2,8],[3,9],[0,6],[1,7]];
function startRagdoll(e,dir,hy,dm){
  if(e.cj){ // CJ: animação "Die" (cai na direção do tiro) + arma cai no chão
    var gn0=e.parts.gn,qq0=new THREE.Quaternion();
    e.cj.face(Math.atan2(dir.x,dir.z));
    gn0.updateWorldMatrix(true,false);gn0.getWorldPosition(tv);gn0.getWorldQuaternion(qq0);
    if(gn0.parent)gn0.parent.remove(gn0);scene.add(gn0);gn0.position.copy(tv);gn0.quaternion.copy(qq0);gn0.visible=true;
    e.gb={vx:e.vx+dir.x*3+(Math.random()-.5)*3,vy:2+Math.random()*3,vz:e.vz+dir.z*3+(Math.random()-.5)*3,wx:(Math.random()-.5)*14,wy:(Math.random()-.5)*14,wz:(Math.random()-.5)*14};
    e.rp=null;e.acc=0;e.g.scale.setScalar(1);return;
  }

  var g=e.g,pts=[],sc=.7+Math.min(dm,6)*.2,spin=(Math.random()-.5)*5,h=1/60,i;
  g.updateMatrixWorld(true);
  for(i=0;i<10;i++){
    var v=new THREE.Vector3(RL[i][0],RL[i][1],RL[i][2]);g.localToWorld(v);
    var w=Math.exp(-Math.pow(v.y-hy,2)/.6)+.3;
    var vx=e.vx*.7+dir.x*7*sc*w+(Math.random()-.5)*2.5-spin*(v.z-e.z)*.3;
    var vy=Math.random()*2.2+.6+dir.y*3*w;
    var vz=e.vz*.7+dir.z*7*sc*w+(Math.random()-.5)*2.5+spin*(v.x-e.x)*.3;
    pts.push({x:v.x,y:v.y,z:v.z,px:v.x-vx*h,py:v.y-vy*h,pz:v.z-vz*h,r:RR[i],iw:RW[i]});
  }
  e.rp=pts;e.acc=0;
  e.rs=RS.map(function(q){var a=pts[q[0]],b=pts[q[1]];return [q[0],q[1],Math.hypot(a.x-b.x,a.y-b.y,a.z-b.z)];});
  var gn=e.parts.gn,qq=new THREE.Quaternion();gn.getWorldPosition(tv);gn.getWorldQuaternion(qq);
  gn.parent.remove(gn);scene.add(gn);gn.position.copy(tv);gn.quaternion.copy(qq);
  e.gb={vx:e.vx+dir.x*3+(Math.random()-.5)*3,vy:2+Math.random()*3,vz:e.vz+dir.z*3+(Math.random()-.5)*3,wx:(Math.random()-.5)*14,wy:(Math.random()-.5)*14,wz:(Math.random()-.5)*14};
  g.position.set(0,0,0);g.rotation.set(0,0,0);var an=e.an;an.body.position.set(0,0,0);an.up.position.set(0,0,0);an.up.rotation.set(0,0,0);[an.hL,an.hR,an.kL,an.kR,an.sL,an.sR,an.eL,an.eR].forEach(function(o){o.rotation.set(0,0,0);});
  rdRender(e);
}
function rdStep(e,h){
  var p=e.rp,i,j,a,b,s;
  for(i=0;i<10;i++){a=p[i];var vx=(a.x-a.px)*.995,vy=(a.y-a.py)*.995,vz=(a.z-a.pz)*.995;a.px=a.x;a.py=a.y;a.pz=a.z;a.x+=vx;a.y+=vy-16*h*h;a.z+=vz;}
  for(var it=0;it<8;it++){
    for(j=0;j<e.rs.length;j++){
      s=e.rs[j];a=p[s[0]];b=p[s[1]];
      var dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,d=Math.hypot(dx,dy,dz)||1e-4,df=(d-s[2])/d/(a.iw+b.iw);
      a.x+=dx*df*a.iw;a.y+=dy*df*a.iw;a.z+=dz*df*a.iw;b.x-=dx*df*b.iw;b.y-=dy*df*b.iw;b.z-=dz*df*b.iw;
    }
    for(i=0;i<10;i++){
      a=p[i];
      var gr=gh(a.x,a.z)+a.r;if(a.y<gr){var v2=a.y-a.py;a.y=gr;a.py=a.y+v2*.2;a.px+=(a.x-a.px)*.25;a.pz+=(a.z-a.pz)*.25;}
      var GL=gl(a.x,a.z);for(j=0;j<GL.length;j++){var k=GL[j];if(!k.hi&&a.y<k.t+a.r)pushK(k,a,a.r);}
    }
  }
}
var _x=new THREE.Vector3(),_y=new THREE.Vector3(),_z=new THREE.Vector3(),_m=new THREE.Matrix4();
function rdRender(e){
  var p=e.rp,pa=e.parts;
  var hp2=new THREE.Vector3((p[0].x+p[1].x)/2,(p[0].y+p[1].y)/2,(p[0].z+p[1].z)/2),sm=new THREE.Vector3((p[2].x+p[3].x)/2,(p[2].y+p[3].y)/2,(p[2].z+p[3].z)/2);
  _x.set(p[3].x-p[2].x,p[3].y-p[2].y,p[3].z-p[2].z).normalize();
  _y.subVectors(sm,hp2).normalize();_z.crossVectors(_x,_y).normalize();_x.crossVectors(_y,_z);
  _m.makeBasis(_x,_y,_z);pa.to.quaternion.setFromRotationMatrix(_m);pa.to.position.addVectors(hp2,sm).multiplyScalar(.5);
  var rx=_x.clone();
  function bas(m,y,px,py,pz){
    var x=rx.clone().addScaledVector(y,-rx.dot(y)).normalize(),z=new THREE.Vector3().crossVectors(x,y);
    _m.makeBasis(x,y,z);m.quaternion.setFromRotationMatrix(_m);m.position.set(px,py,pz);
  }
  function limb(m,a,b){bas(m,new THREE.Vector3(a.x-b.x,a.y-b.y,a.z-b.z).normalize(),(a.x+b.x)/2,(a.y+b.y)/2,(a.z+b.z)/2);}
  limb(pa.lL,p[0],p[6]);limb(pa.lR,p[1],p[7]);limb(pa.aL,p[2],p[8]);limb(pa.aR,p[3],p[9]);
  bas(pa.hd,new THREE.Vector3(p[5].x-p[4].x,p[5].y-p[4].y,p[5].z-p[4].z).normalize(),p[5].x,p[5].y,p[5].z);
}
function gunStep(e,dt){
  var gb=e.gb,m=e.parts.gn;gb.vy-=16*dt;
  m.position.x+=gb.vx*dt;m.position.y+=gb.vy*dt;m.position.z+=gb.vz*dt;
  m.rotateX(gb.wx*dt);m.rotateY(gb.wy*dt);m.rotateZ(gb.wz*dt);
  var gy6=gh(m.position.x,m.position.z)+.06;if(m.position.y<gy6){m.position.y=gy6;gb.vy=gb.vy<-1.5?-gb.vy*.3:0;gb.vx*=.6;gb.vz*=.6;gb.wx*=.5;gb.wy*=.5;gb.wz*=.5;}
}
function spawn(minD){
  if(!botsOn)return;
  var x,z,ok,tries=0,pcx=needCrew();
  if(pcx){do{var aa=Math.random()*6.283,rr=5+Math.random()*9;x=pcx.x+Math.sin(aa)*rr;z=pcx.z+Math.cos(aa)*rr;ok=free(x,z,1.5);tries++;}while(!ok&&tries<40);if(!ok)pcx=null;tries=0;}
  if(!pcx)do{
    var rq2=SF.rp();x=rq2.x;z=rq2.z;
    ok=Math.hypot(x-P.x,z-P.z)>minD;
    ok=ok&&free(x,z,1.5);
    tries++;
  }while(!ok&&tries<60);
  mkEnemy(x,z);
  if(pcx){var ne=enemies[enemies.length-1];ne.pc=pcx;pcx.crew.push(ne);}
}
function hitEnemy(e,dmg,dir,hy){
  if(e.pcm==='walk')e.pcm=null;
  e.hp-=dmg;e.fl=.12;
  if(e.hp>0){e.stg=.22+Math.random()*.14;e.stg0=e.stg;e.cool=Math.max(e.cool,.35);e.aim=Math.max(0,(e.aim||0)-.9);if(e.state!=='chase'){e.rt=.2;}callOut(e);}
  e.bm.emissive.setHex(0xff2222);e.hm.emissive.setHex(0xff2222);
  if(e.state!=='chase')e.mode='';
  e.state='chase';e.lost=0;e.lx=P.x;e.lz=P.z;e.reCover=1;
  if(e.hp<=0&&!e.dead){e.dead=true;e.t=0;if(e.pcm)leaveCar(e);e.cone.visible=false;kills++;cash+=60;hudHp();if(kills%POL_KILLS===0)polDispatch();startRagdoll(e,dir,hy,dmg);}
}
// ===== IA ESTILO GTA SAN ANDREAS =====
// percepção (visão ampla + "sentido" curto + audição de tiros), tempo de reação, mira que "esquenta",
// rajadas com pausa, munição/recarga, strafe, avançar/recuar até a distância ideal, cobertura com tiro às cegas,
// recuo ao ser ferido (stagger), abaixar sob fogo, busca na última posição conhecida e pedido de reforço.
var WT={
  patrulha:{mag:12,bn:[1,2],iv:.6,ps:[1.1,2],rl:2.2,rng:24,pf:[11,17],sp:.045},
  policial:{mag:12,bn:[1,3],iv:.42,ps:[1,1.9],rl:2.2,rng:26,pf:[9,15],sp:.04},
  swat:{mag:24,bn:[2,4],iv:.18,ps:[1.1,2],rl:2.5,rng:28,pf:[8,14],sp:.06},
  pesado:{mag:24,bn:[2,4],iv:.22,ps:[1,1.8],rl:2.8,rng:28,pf:[5,10],sp:.055},
  militar:{mag:30,bn:[3,5],iv:.15,ps:[1.1,2],rl:2.6,rng:30,pf:[8,14],sp:.05}
};
var pSpd=0,pPx=0,pPz=0,ALN=0;
function wt(e){return WT[e.type]||WT.policial;}
function shootE(e,run,tx,ty,tz,sm){
  var W=wt(e),fx=-Math.sin(e.yaw),fz=-Math.cos(e.yaw),ox=e.x+fx*.75,oy=gh(e.x,e.z)+(e.cr>.5?.9:1.32),oz=e.z+fz*.75,tg=tx!==undefined;
  var px2=P.x,pz2=P.z;
  if(!tg&&vm!=='foot'&&myCar&&Math.abs(myCar.v)>2){var tl=Math.hypot(P.x-ox,P.z-oz)/26;px2+=-Math.sin(myCar.yaw)*myCar.v*tl*.8;pz2+=-Math.cos(myCar.yaw)*myCar.v*tl*.8;}   // mira à frente do carro em movimento
  var dx=(tg?tx:px2)-ox,dy=(tg?ty:(vm==='foot'?cam.position.y-.35:P.gy+1.0))-oy,dz=(tg?tz:pz2)-oz,d=Math.hypot(dx,dy,dz)||1;
  // precisão: pior de longe, contra alvo em movimento, correndo, ferido e nos primeiros tiros (mira "esquenta")
  var sp=W.sp*(e.acc||1)*(run?1.8:1)*(1+Math.min(d,32)/18)*(1+Math.min(pSpd,9.5)*.07)*(1+Math.max(0,1-e.aim/2.4)*2.2)*(e.stg>0?2:1)*(sm||1);
  var v=new THREE.Vector3(dx/d+(Math.random()-.5)*sp,dy/d+(Math.random()-.5)*sp*.6,dz/d+(Math.random()-.5)*sp).normalize().multiplyScalar(20);
  var m=new THREE.Mesh(eBG,eBM);m.position.set(ox,oy,oz);scene.add(m);ebul.push({m:m,v:v,l:2.5,l0:2.5,own:(e.pcm?e.pc:null),dm:6*(e.dmg||1)});
  if(d<45&&typeof sfx==='function')try{sfx(Math.max(.05,.55-d/80));}catch(er){}
}
function startRl(e){if(e.rl>0)return;e.rl=wt(e).rl*(.9+Math.random()*.3);e.rl0=e.rl;}
// dispara com munição, rajadas e pausa entre elas
function eFire(e,run,tx,ty,tz,sm){
  var W=wt(e);
  if(e.rl>0||e.ammo<=0||e.stg>0||e.rt>0)return false;
  shootE(e,run,tx,ty,tz,sm);e.ammo--;
  if(--e.bs>0)e.cool=W.iv;
  else{e.bs=W.bn[0]+(Math.random()*(W.bn[1]-W.bn[0]+1)|0);e.cool=W.iv+W.ps[0]+Math.random()*(W.ps[1]-W.ps[0]);e.bEnd=1;}
  if(e.ammo<=0){startRl(e);e.cool=Math.max(e.cool,.4);}
  return true;
}
// quem vê/é atingido avisa os vizinhos (como a gangue/polícia no GTA SA)
function callOut(e){
  for(var i=0;i<enemies.length;i++){var o=enemies[i];
    if(o===e||o.dead||o.pcm||o.state==='chase')continue;
    if(Math.hypot(o.x-e.x,o.z-e.z)<30){o.state='chase';o.lost=3;o.mode='';o.lx=e.lx+(Math.random()-.5)*6;o.lz=e.lz+(Math.random()-.5)*6;o.rt=.3+Math.random()*.6;o.aim=0;o.cool=Math.max(o.cool,.8+Math.random()*.6);}
  }
}
// barulho dos tiros do jogador: atrai quem está perto e faz quem está na mira se abaixar
function enemyHear(){
  var fx=-Math.sin(P.yaw),fz=-Math.cos(P.yaw);
  for(var i=0;i<enemies.length;i++){var o=enemies[i];
    if(o.dead||o.pcm)continue;
    var dx=o.x-P.x,dz=o.z-P.z,d=Math.hypot(dx,dz)||1;
    if(d>46)continue;
    if(o.state!=='chase'){if(Math.random()<.75){o.state='chase';o.lost=2;o.mode='';o.lx=P.x+(Math.random()-.5)*10;o.lz=P.z+(Math.random()-.5)*10;o.rt=.35+Math.random()*.6;o.aim=0;o.cool=Math.max(o.cool,.8);}}
    else if(!o.sn){o.lx=P.x+(Math.random()-.5)*7;o.lz=P.z+(Math.random()-.5)*7;o.lost=Math.min(o.lost,3);}
    if(d<36&&(dx*fx+dz*fz)/d>.97&&o.sn&&o.duck<=0&&Math.random()<.55)o.duck=.5+Math.random()*.7;   // na mira: abaixa
  }
}

// ===== ESQUADRÃO: fichas de ataque (nem todos atiram ao mesmo tempo), flanco, avanço por lances =====
var sqT=0,sqS=0;
function squadTick(dt){
  sqT-=dt;if(sqT>0)return;var h=.8;sqT=h;
  var act=[],i,e;
  for(i=0;i<enemies.length;i++){e=enemies[i];
    if(!e.dead&&!e.pcm&&e.state==='chase')act.push(e);else{e.role='';}
  }
  if(!act.length){sqS=0;return;}
  sqS=pSpd<1.8?sqS+h:0;
  act.sort(function(p,q){return (p.sn?0:100)+Math.hypot(p.x-P.x,p.z-P.z)-((q.sn?0:100)+Math.hypot(q.x-P.x,q.z-P.z));});
  var maxA=2+DIFI+(act.length>6?1:0),nA=0,hasF=false;
  for(i=0;i<act.length;i++){e=act[i];
    if(e.tkc>0)e.tkc-=h;
    if(e.role==='atk'){e.tk-=h;if(e.type!=='pesado'&&e.tk<=0&&act.length>maxA){e.role='';e.tkc=3+Math.random()*2;}else nA++;}
    if(e.role==='flank')hasF=true;
  }
  for(i=0;i<act.length;i++){e=act[i];
    if(e.role==='atk'||e.role==='flank')continue;
    if(e.type==='pesado'||(nA<maxA&&!(e.tkc>0))){e.role='atk';e.tk=4+Math.random()*3;nA++;}
    else e.role='cover';
  }
  // flanco: com 3+ ativos e o jogador parado, um deles (de preferência SWAT) contorna pela lateral
  if(!hasF&&act.length>=3&&sqS>2.5&&Math.random()<.5){
    var pick=null;
    for(i=act.length-1;i>=0;i--){e=act[i];if(e.type==='pesado'||e.hp<e.hp0*.5||e.rl>0)continue;if(!pick||(e.type==='swat'&&pick.type!=='swat'))pick=e;}
    if(pick&&Math.hypot(pick.x-P.x,pick.z-P.z)>12){pick.role='flank';setMode(pick,'decide');}
  }
}
function flankPoint(e){
  var base=Math.atan2(e.x-P.x,e.z-P.z),sd=Math.random()<.5?-1:1;
  for(var t=0;t<8;t++){var an=base+sd*(1.15+Math.random()*.5)*(t%2?-1:1),r=12+Math.random()*4,x=P.x+Math.sin(an)*r,z=P.z+Math.cos(an)*r;
    if(free(x,z,1.2))return {x:x,z:z};}
  return null;
}
function setMode(e,m){e.mode=m;e.mt=0;}
function ext(k,ux,uz){return k.hx===undefined?k.r:Math.min(k.hx/Math.max(Math.abs(ux),.001),k.hz/Math.max(Math.abs(uz),.001));}
function sup(k,vx,vz){return k.hx===undefined?k.r:Math.abs(vx)*k.hx+Math.abs(vz)*k.hz;}
function coverPos(k,px,pz){var ux=k.x-px,uz=k.z-pz,l=Math.hypot(ux,uz)||1;ux/=l;uz/=l;var o=ext(k,ux,uz)+.9;return {x:k.x+ux*o,z:k.z+uz*o,k:k};}
function peekPos(e){var k=e.cvk,ux=k.x-e.lx,uz=k.z-e.lz,l=Math.hypot(ux,uz)||1;ux/=l;uz/=l;var o=sup(k,-uz,ux)*.8+.8,d=ext(k,ux,uz)+.9;return {x:k.x+ux*d-uz*o*e.side,z:k.z+uz*d+ux*o*e.side};}
function coverCars(){var a=[];for(var i=0;i<cars.length;i++){var c=cars[i];if(c.pol&&!c.dead&&c!==myCar&&!c.burn&&(c.st==='parked'||c.st==='exit'||c.st==='stop'))a.push({x:c.x,z:c.z,r:Math.max(c.hw,c.hl)*.85,b:c.y,t:c.y+1.35,car:c});}return a;}
function coverOK(k){return k.car?(!k.car.dead&&(k.car.st==='parked'||k.car.st==='exit'||k.car.st==='stop')):colliders.indexOf(k)>=0;}
// mode: 0 normal · 1 avançar (cobertura mais perto do jogador) · 2 recuar (longe do jogador)
function findCover(e,px,pz,mode){
  var best=null,bs=1e9,skip=e.reloc;e.reloc=null;mode=mode||0;
  var list=colliders.concat(coverCars()),de=Math.hypot(e.x-px,e.z-pz);
  for(var i=0;i<list.length;i++){
    var k=list[i];
    if(k.nc||k===skip||Math.hypot(k.x-e.x,k.z-e.z)>26||Math.hypot(k.x-px,k.z-pz)<2)continue;
    var c=coverPos(k,px,pz),dp=Math.hypot(c.x-px,c.z-pz),bad=!SF.inside(c.x,c.z)||dp<5;
    if(mode===1&&(dp<7||dp>de-3))bad=true;
    if(mode===2&&dp<12)bad=true;
    for(var j=0;j<colliders.length&&!bad;j++)if(colliders[j]!==k&&dk(colliders[j],c.x,c.z)<.6)bad=true;
    for(var q=0;q<enemies.length&&!bad;q++){var o=enemies[q];if(o!==e&&!o.dead&&o.cv&&Math.hypot(o.cv.x-c.x,o.cv.z-c.z)<1.6)bad=true;}
    if(bad)continue;
    if(!k.car&&los(c.x,c.z,px,pz,gh(c.x,c.z)+.85,gh(px,pz)+1.6))continue;
    var sc=mode===1?dp+Math.hypot(c.x-e.x,c.z-e.z)*.3+Math.random()*2:(mode===2?Math.hypot(c.x-e.x,c.z-e.z)-dp*.6+Math.random()*2:Math.hypot(c.x-e.x,c.z-e.z)+(k.r<1.3?2.5:0)+Math.random()*3);
    if(k.car)sc-=2;
    if(sc<bs){bs=sc;best=c;}
  }
  return best;
}
function steer(e,tx,tz,k){
  var ax=e.x-k.x,az=e.z-k.z,bx=tx-k.x,bz=tz-k.z,sx=bx-ax,sz=bz-az,sl=sx*sx+sz*sz||1;
  var u=Math.max(0,Math.min(1,-(ax*sx+az*sz)/sl));
  if(k.hx!==undefined){ // caixas: usa a geometria real
    var blk=false;for(var q=1;q<=10&&!blk;q++){var u2=q/10;if(dk(k,e.x+(tx-e.x)*u2,e.z+(tz-e.z)*u2)<.35)blk=true;}
    if(!blk)return {x:tx,z:tz};
  }else if(Math.hypot(ax+sx*u,az+sz*u)>=k.r+.8)return {x:tx,z:tz};
  var ta=Math.atan2(az,ax),df=adiff(ta,Math.atan2(bz,bx)),st=Math.min(Math.abs(df),.8)*(df<0?-1:1),R=k.r+1.3;
  return {x:k.x+Math.cos(ta+st)*R,z:k.z+Math.sin(ta+st)*R};
}
function steerAll(e,tx,tz,self){ // desvia de qualquer obstáculo no caminho
  for(var i=0;i<colliders.length;i++){var k=colliders[i];if(k===self||k.nc||Math.hypot(k.x-e.x,k.z-e.z)>14)continue;var s2=steer(e,tx,tz,k);if(s2.x!==tx||s2.z!==tz)return s2;}
  return {x:tx,z:tz};
}
function updEnemy(e,dt){
  e.dtL=dt;
  if(e.fl>0){e.fl-=dt;if(e.fl<=0){e.bm.emissive.setHex(0);e.hm.emissive.setHex(0);}}
  if(e.dead){
    e.t+=dt;
    if(e.cj&&e.t<4.5){try{e.cj.upd(dt,{dead:1,yaw:e.yaw,keepY:1});}catch(er){e.cjErr=1;}e.parts.gn.visible=true;}
    if(e.rp&&e.t<5){e.acc+=dt;var n=0;while(e.acc>=1/60&&n<3){rdStep(e,1/60);e.acc-=1/60;n++;}rdRender(e);}
    if(e.gb&&e.t<4)gunStep(e,dt);
    if(e.t>7){scene.remove(e.g);scene.remove(e.parts.gn);e.rm=1;}
    return;
  }
  if(e.pcm){carCrew(e,dt);return;}
  var W=wt(e);
  e.cool-=dt*(e.cdm||1);var ox0=e.x,oz0=e.z;
  if(e.rl>0){e.rl-=dt;if(e.rl<=0){e.rl=0;e.ammo=W.mag;e.bs=1;}}
  if(e.stg>0)e.stg-=dt;if(e.duck>0)e.duck-=dt;if(e.rt>0)e.rt-=dt;
  var dx=P.x-e.x,dz=P.z-e.z,d=Math.hypot(dx,dz)||.001,seen=false;
  var fx=-Math.sin(e.yaw),fz=-Math.cos(e.yaw);
  // visão estilo SA: cone largo à frente + círculo curto de "sentido" ao redor; checada ~12x por segundo
  e.lt-=dt;
  if(e.lt<=0){
    e.lt=.07+Math.random()*.05;
    var vr=VR*(crouch?.75:1),near=d<4;
    e.sn=!P.dead&&d<vr&&((dx*fx+dz*fz)/d>Math.cos(HALF)||near)&&los(e.x,e.z,P.x,P.z,gh(e.x,e.z)+(e.cr>.5?.9:1.55),cam.position.y-.1);
  }
  seen=e.sn&&!P.dead;
  if(seen){
    if(e.state!=='chase'){e.state='chase';e.mode='';e.rt=.7+Math.random()*.8;e.aim=0;e.cool=Math.max(e.cool,1);e.lx=P.x;e.lz=P.z;callOut(e);}
    e.lost=0;e.lx=P.x;e.lz=P.z;
    if(e.rt<=0)e.aim+=dt;
  }else{
    e.aim=Math.max(0,e.aim-dt*.5);
    if(e.state==='chase'){
      var md0=e.mode;
      e.lost+=dt*((md0==='hide'||md0==='peek'||md0==='toCover'||md0==='blind')?.35:1);
      if(pIn&&d<48&&e.lost>1.2){e.lx=P.x;e.lz=P.z;e.lost=Math.min(e.lost,4);}   // o jogador entrou numa casa: eles vão atrás
      if(P.dead||e.lost>10){e.state='patrol';e.mode='';e.cvk=null;e.cv=null;e.wait=0;newTarget(e);}
    }
  }
  var al=e.state==='chase';
  if(al!==e.alert){e.alert=al;e.cone.material=al?coneA:coneI;}
  var want=e.yaw,rate=3,sp=0,mv=null,md='',hpf=e.hp/(e.hp0||e.hp||1);
  function fwd(tx,tz){var q=navWp(e,tx,tz,dt),qx=q.x-e.x,qz=q.z-e.z,ql=Math.hypot(qx,qz)||1;return {x:qx/ql,z:qz/ql};}
  if(al){
    e.mt+=dt;e.dcd-=dt;
    if(!e.mode)setMode(e,'decide');
    if(e.cvk&&!coverOK(e.cvk)){e.cvk=null;e.cv=null;if(e.mode==='toCover'||e.mode==='hide'||e.mode==='peek'||e.mode==='blind')setMode(e,'decide');}
    if(seen&&e.mode==='search')setMode(e,'decide');
    if(!seen&&pIn&&d<48&&e.lost>1.2&&e.mode!=='search'&&e.mode!=='flank'&&e.mode!=='decide')setMode(e,'search');   // jogador numa casa: vão até lá dentro
    if(!seen&&(e.mode==='stand'||e.mode==='strafe'||e.mode==='charge')&&e.lost>.7)setMode(e,'search');
    if(e.reCover){e.reCover=0;if(e.dcd<=0&&(e.mode==='stand'||e.mode==='strafe'||e.mode==='peek'||e.mode==='charge'))setMode(e,'decide');}
    if(seen&&d<4.5&&e.mode!=='charge'&&e.mode!=='decide'&&e.type!=='patrulha')setMode(e,'charge');
    if(e.mode==='decide'){
      e.dcd=1.2;
      var role=e.role||'atk',cp=null,far=Math.hypot(e.lx-e.x,e.lz-e.z)<24;
      if(role==='flank'){var fp=flankPoint(e);if(fp){e.fw=fp;e.cv=null;e.cvk=null;setMode(e,'flank');}else{e.role='';role='atk';}}
      if(e.mode==='decide'){
        // ferido: recua pra cobertura distante e toma fôlego (uma vez)
        if(hpf<.3&&far&&e.type!=='pesado'&&Math.random()<.7){cp=findCover(e,e.lx,e.lz,2);if(cp){e.cv=cp;e.cvk=cp.k;e.rtr=1;setMode(e,'toCover');}}
        if(e.mode==='decide'){
          var wantCover=(hpf<.55||e.ammo<=W.mag*.2||e.duck>0||role==='cover'||Math.random()<(e.type==='patrulha'?.6:.35))&&far&&e.type!=='pesado';
          if(wantCover){
            // quem está em cobertura às vezes avança por lances (de cobertura em cobertura)
            if(role==='cover'&&e.type!=='patrulha'&&Math.random()<.45)cp=findCover(e,e.lx,e.lz,1);
            if(!cp)cp=findCover(e,e.lx,e.lz,0);
          }
          if(cp){e.cv=cp;e.cvk=cp.k;setMode(e,'toCover');}
          else{e.cv=null;e.cvk=null;
            if(d<8||(e.type==='pesado'&&Math.random()<.6))setMode(e,'charge');
            else{e.side=Math.random()<.5?-1:1;e.sdT=1+Math.random()*1.2;setMode(e,Math.random()<.55?'strafe':'stand');}}
        }
      }
    }
    md=e.mode;
    var face=Math.atan2(-dx,-dz);
    if(e.rt>0){
      // tempo de reação: vira pro jogador sem atirar ainda
      want=Math.atan2(-(e.lx-e.x),-(e.lz-e.z));rate=8;
    }else if(md==='stand'||md==='strafe'){
      if(seen){
        want=face;rate=9;
        var pfm=(W.pf[0]+W.pf[1])/2;
        if(md==='strafe'){
          e.sdT-=dt;if(e.sdT<=0){e.side=-e.side;e.sdT=1+Math.random()*1.4;}
          mv={x:-dz/d*e.side,z:dx/d*e.side};sp=2.6;
          if(d>W.pf[1]+3){mv=fwd(P.x,P.z);sp=3.6;}else if(d<W.pf[0]-2){mv={x:-dx/d,z:-dz/d};sp=2.6;}
        }else{
          if(d>W.pf[1]){mv=fwd(P.x,P.z);sp=3.6;}
          else if(d<W.pf[0]-1){mv={x:-dx/d,z:-dz/d};sp=2.6;}
        }
        if(e.rl>0){mv={x:-dz/d*e.side,z:dx/d*e.side};sp=3;}
        if(d<W.rng&&e.cool<=0&&Math.abs(adiff(e.yaw,face))<.2)eFire(e,sp>3?1:0);
      }
      if(e.dcd<=0&&e.mt>(md==='strafe'?3.5:4.5))setMode(e,'decide');
      if(e.role==='cover'&&e.dcd<=0&&e.mt>1.3&&e.type!=='pesado')setMode(e,'decide');   // sem ficha de ataque: sai do campo aberto
    }else if(md==='charge'){
      if(seen){
        want=face;rate=9;
        if(d>4){mv=fwd(P.x,P.z);sp=5;}
        else if(d<2.2){mv={x:-dx/d,z:-dz/d};sp=2.5;}
        if(d<20&&e.cool<=0&&Math.abs(adiff(e.yaw,face))<.25)eFire(e,1);
      }else setMode(e,'search');
      if(e.mt>6)setMode(e,'decide');
    }else if(md==='flank'){
      // contorna pela lateral e abre fogo de um ângulo inesperado
      var fw=e.fw||{x:e.lx,z:e.lz},fd=Math.hypot(fw.x-e.x,fw.z-e.z);
      if(seen&&d<20){e.role='atk';e.tk=5;setMode(e,'strafe');e.side=Math.random()<.5?-1:1;e.sdT=1.2;}
      else if(fd>2.5){var f4=fwd(fw.x,fw.z);want=Math.atan2(-f4.x,-f4.z);rate=8;sp=5;}
      else{e.fw=null;var np=flankPoint(e);if(np&&e.mt<8){e.fw={x:(np.x+P.x)/2,z:(np.z+P.z)/2};}else{e.role='';setMode(e,'search');}}
      if(e.mt>11){e.role='';setMode(e,'decide');}
    }else if(md==='search'){
      // vai à última posição conhecida, olha ao redor e desiste
      var ex=e.lx-e.x,ez=e.lz-e.z,ed=Math.hypot(ex,ez);
      if(ed>1.6){var f2=fwd(e.lx,e.lz);want=Math.atan2(-f2.x,-f2.z);rate=7;sp=4.2;}
      else{e.yaw+=1.5*dt*e.side;want=e.yaw;}
      if(e.mt>7)setMode(e,'decide');
    }else if(md==='toCover'){
      var tg=navWp(e,e.cv.x,e.cv.z,dt);
      var tdx=tg.x-e.x,tdz=tg.z-e.z,tl=Math.hypot(tdx,tdz)||1;
      want=Math.atan2(-tdx,-tdz);rate=9;sp=5.4;
      if(seen){want=face;rate=10;mv={x:tdx/tl,z:tdz/tl};if(e.cool<=0&&Math.abs(adiff(e.yaw,face))<.3)eFire(e,1);}
      if(Math.hypot(e.cv.x-e.x,e.cv.z-e.z)<.7){
        setMode(e,'hide');e.hideT=2.5+Math.random()*2.5;if(e.rtr)e.hideT=Math.max(e.hideT,5);
        if(e.ammo<W.mag*.6)startRl(e);
        if(e.rl>0)e.hideT=Math.max(e.hideT,e.rl+.4);
      }else if(e.mt>8)setMode(e,'decide');
    }else if(md==='hide'){
      want=Math.atan2(-(e.lx-e.x),-(e.lz-e.z));rate=5;
      if(e.ammo<=0&&!e.rl)startRl(e);
      e.hideT-=dt;
      if(e.rtr&&!e.healed&&e.mt>4&&(e.type==='policial'||e.type==='patrulha')){e.healed=1;e.hp=Math.min(e.hp0,e.hp+e.hp0*.28);e.rtr=0;}
      if(seen&&e.dcd<=0&&e.mt>4){e.reloc=e.cvk;setMode(e,'decide');}
      else if(e.rl<=0&&e.ammo>0&&e.hideT>1&&e.mt>1&&e.cool<=0&&e.cvk&&e.cvk.t-gh(e.cvk.x,e.cvk.z)<1.45&&Math.random()<dt*.9){e.bf=2+(Math.random()*3|0);setMode(e,'blind');}   // tiro às cegas por cima da cobertura
      else if(e.hideT<=0&&e.rl<=0){e.pk=1+(Math.random()*3|0);e.side=Math.random()<.5?-1:1;setMode(e,'peek');}
    }else if(md==='blind'){
      want=Math.atan2(-(e.lx-e.x),-(e.lz-e.z));rate=8;
      if(e.mt>.4&&e.cool<=0&&e.bf>0){if(eFire(e,0,e.lx+(Math.random()-.5)*5,gh(e.lx,e.lz)+.9+Math.random()*.6,e.lz+(Math.random()-.5)*5,2.4))e.bf--;}
      if(e.bf<=0||e.ammo<=0||e.mt>3||(seen&&e.dcd<=0&&e.mt>1.5)){setMode(e,'hide');e.hideT=1+Math.random()*1.6;}
    }else if(md==='peek'){
      var pp=peekPos(e),back=false;
      if(seen){
        want=face;rate=9;
        if(e.cool<=0&&Math.abs(adiff(e.yaw,face))<.2&&eFire(e)&&e.bEnd){e.bEnd=0;if(--e.pk<=0)back=true;}
      }else{
        var qx=pp.x-e.x,qz=pp.z-e.z,ql=Math.hypot(qx,qz);
        want=Math.atan2(-(e.lx-e.x),-(e.lz-e.z));rate=8;
        if(ql>.4){sp=3.6;mv={x:qx/ql,z:qz/ql};}else if(e.mt>2.8)back=true;
      }
      if(e.mt>5||(e.ammo<=0&&!e.rl))back=true;
      if(back){e.peeks++;if(e.peeks>=6){e.peeks=0;e.reloc=e.cvk;setMode(e,'decide');}else if(e.cvk){e.cv=coverPos(e.cvk,e.lx,e.lz);setMode(e,'toCover');}else setMode(e,'decide');}
    }
  }else if(e.wait>0){
    e.wait-=dt;want=e.look;rate=1.5;
    if(e.wait<=0)newTarget(e);
  }else{
    var tx=e.tx-e.x,tz=e.tz-e.z,td=Math.hypot(tx,tz);e.pt+=dt;
    if(td<1||e.pt>10){e.wait=1.5+Math.random()*2.5;e.look=e.yaw+(Math.random()-.5)*3;}
    else{var f3=fwd(e.tx,e.tz);want=Math.atan2(-f3.x,-f3.z);rate=3;sp=1.9;}
  }
  if(e.stg>0){sp=0;mv=null;}   // ferido: cambaleia e para
  e.crw=(al&&(md==='hide'||md==='blind'))||e.duck>0?1:0;
  sp*=e.spd||1;var df=adiff(e.yaw,want);
  e.yaw+=Math.max(-rate*dt,Math.min(rate*dt,df));
  if(sp&&mv){e.x+=mv.x*sp*dt;e.z+=mv.z*sp*dt;}else if(sp&&Math.abs(adiff(e.yaw,want))<.8){e.x+=-Math.sin(e.yaw)*sp*dt;e.z+=-Math.cos(e.yaw)*sp*dt;}
  for(var i=0;i<colliders.length;i++){var c=colliders[i];if(!c.hi&&Math.abs(c.x-e.x)<c.r+.7&&Math.abs(c.z-e.z)<c.r+.7)pushK(c,e,.5);}
  for(var cj=0;cj<cars.length;cj++)carPush(cars[cj],e,.5);
  SF.clamp(e);
  e.vx=(e.x-ox0)/Math.max(dt,.001);e.vz=(e.z-oz0)/Math.max(dt,.001);
  e.g.position.set(e.x,gh(e.x,e.z),e.z);animE(e,dt,sp);
  if(!e.cj)e.g.rotation.y=e.yaw;
}
function stepEnemies(dt,t){
  PNB=2;pIn=!P.dead&&inBldg(P.x,P.z);
  pSpd=Math.hypot(P.x-pPx,P.z-pPz)/Math.max(dt,.001);pPx=P.x;pPz=P.z;squadTick(dt);
  dmgA=Math.max(0,dmgA-dt*2.2);dmgEl.style.opacity=P.dead?.55:dmgA;
  for(var i=enemies.length-1;i>=0;i--){var e=enemies[i];updEnemy(e,dt);if(e.rm){enemies.splice(i,1);spawnQ.push(2);}}
  for(var s=spawnQ.length-1;s>=0;s--){spawnQ[s]-=dt;if(spawnQ[s]<=0){spawnQ.splice(s,1);spawn(35);}}
  for(var b=ebul.length-1;b>=0;b--){
    var q=ebul[b],p=q.m.position,n=Math.ceil(26*dt/.3),gone=false;q.l-=dt;
    for(var k=0;k<n&&!gone;k++){
      p.x+=q.v.x*dt/n;p.y+=q.v.y*dt/n;p.z+=q.v.z*dt/n;
      if(p.y<=gh(p.x,p.z)+.03){gone=true;break;}
      var L=gl(p.x,p.z);for(var c=0;c<L.length;c++)if(hitK(L[c],p)){gone=true;break;}
      if(!gone)for(var cq=0;cq<cars.length;cq++){var cr=cars[cq];if(cr===q.own&&q.l>q.l0-.5)continue;if(inCar(cr,p)){if(cr===myCar&&vm==='drive'&&!P.dead){var gz2=glassHit(cr,p,q.v);if(gz2===-1)continue;gone=true;if(gz2===1)hurt(q.dm||6,cr.y+1.0);else if(gz2===0)carBullet(cr,p,{v:q.v,d:(q.dm||10)/6});else burst(p,spM);}else{gone=true;carBullet(cr,p,{v:q.v,d:(q.dm||10)/(cr===myCar?6:9)});}break;}}
      if(!gone&&vm==='foot'&&!P.dead&&Math.hypot(p.x-P.x,p.z-P.z)<.55&&p.y>cam.position.y-1.7&&p.y<cam.position.y+.15){hurt(q.dm||10,p.y);gone=true;}
    }
    if(gone||q.l<=0){scene.remove(q.m);ebul.splice(b,1);}
  }
}
// ======================= CARROS (modelos low poly embutidos) =======================
var cars=[],myCar=null,vm='foot',seq=null,viewM=0,orbY=0,orbP=0,orbT=0,camB=null,camYawS=0,sirT=0;
var carIn={thr:0,str:0,hb:0},ctmp={x:0,z:0},ctmp2={x:0,z:0},cvp={x:0,y:0,z:0},cvPose={x:0,y:0,z:0,yaw:0,pitch:0};
var CZ=[-1.35,0,1.45],DOPEN=1.15;
var carBtn=document.getElementById('carbtn'),cbT='',engS=null,sirS=null;
function ease(u){u=u<0?0:(u>1?1:u);return u*u*(3-2*u);}
function lerp(a,b,u){return a+(b-a)*u;}
function lerpA(a,b,u){return a+adiff(a,b)*u;}
function b64buf(s){var b=atob(s),n=b.length,u=new Uint8Array(n);for(var i=0;i<n;i++)u[i]=b.charCodeAt(i);return u.buffer;}
function mkGeo(p){
  var buf=b64buf(p.b),nv=p.nv,ni=p.ni,o=0,i;
  var pi=new Int16Array(buf.slice(o,o+nv*6));o+=nv*6;
  var ps=new Float32Array(nv*3);for(i=0;i<nv*3;i++)ps[i]=pi[i]/4000;
  var nr=new Int8Array(buf.slice(o,o+nv*3));o+=nv*3+((nv*3)%2);
  var uv=new Uint16Array(buf.slice(o,o+nv*4));o+=nv*4;
  var ix=new Uint16Array(buf.slice(o,o+ni*2));
  var g=new THREE.BufferGeometry();
  g.setAttribute('position',new THREE.BufferAttribute(ps,3));
  g.setAttribute('normal',new THREE.BufferAttribute(nr,3,true));
  g.setAttribute('uv',new THREE.BufferAttribute(uv,2,true));
  g.setIndex(new THREE.BufferAttribute(ix,1));
  return g;
}
function carMats(D){
  if(D.m)return D.m;
  var im=new Image(),tx=new THREE.Texture(im);
  im.onload=function(){tx.needsUpdate=true;};im.src=D.tex;
  tx.magFilter=THREE.NearestFilter;tx.minFilter=THREE.NearestFilter;tx.generateMipmaps=false;
  D.m={p:new THREE.MeshLambertMaterial({map:tx,side:THREE.DoubleSide}),g:new THREE.MeshLambertMaterial({color:0xa9cfe0,emissive:0x0d1a24,transparent:true,opacity:.42,depthWrite:false,side:THREE.DoubleSide})};
  return D.m;
}
function mkCar(key,x,z,yaw){
  var D=CARD[key],M=carMats(D),g=new THREE.Group(),bd=new THREE.Group(),defs=[],bmat=M.p.clone(),gm2=M.g.clone();
  g.rotation.order='YXZ';g.add(bd);scene.add(g);
  function pm(name,mt,par){var p=D.parts[name];if(!p)return null;var m=new THREE.Mesh(mkGeo(p),mt);(par||bd).add(m);if(/^(body|bodyG|door[LR]G?)$/.test(name))defs.push({g:m.geometry,off:par?par.position:null,col:/G$/.test(name)?0:1});return m;}
  var pol=key==='car2';
  pm('body',bmat);pm('bodyG',gm2);
  var sir=[];
  if(pol){sir.push(pm('sirenL',new THREE.MeshBasicMaterial({color:0x550000})));sir.push(pm('sirenR',new THREE.MeshBasicMaterial({color:0x00103a})));}
  var doors={};
  ['L','R'].forEach(function(k){
    var h=D.doors[k].hinge,dg=new THREE.Group();dg.position.set(h[0],h[1],h[2]);bd.add(dg);
    pm('door'+k,bmat,dg);pm('door'+k+'G',gm2,dg);
    doors[k]={g:dg,a:0,goal:0,sgn:k==='L'?-1:1,was:0};
  });
  var wh=[];
  D.wheels.forEach(function(w,j){var sg=new THREE.Group();sg.position.set(w.c[0],w.c[1],w.c[2]);bd.add(sg);var m=pm('wheel'+j,M.p,sg);wh.push({s:sg,m:m,fr:w.c[2]<0,r:w.r});});
  // interior simples (banco, painel, volante)
  var s=D.seat,sx=s[0],sy=s[1],sz=s[2],inM=mat(0x2b2c30),stM=mat(pol?0x2a3a52:0x3a2a20),dkM=mat(0x16171a);
  function ib(w,h,d,m,px,py,pz,rx){var b=new THREE.Mesh(new THREE.BoxGeometry(w,h,d),m);b.position.set(px,py,pz);if(rx)b.rotation.x=rx;bd.add(b);return b;}
  ib(1.7,.05,2.3,inM,0,.3,.15);
  [sx,-sx].forEach(function(px){ib(.52,.12,.55,stM,px,sy-.07,sz);ib(.5,.58,.1,stM,px,sy+.26,sz+.3,.12);});
  ib(1.55,.12,.5,stM,0,sy-.07,sz+1.0);ib(1.5,.5,.1,stM,0,sy+.22,sz+1.3,.1);
  ib(1.65,.2,.3,dkM,0,sy+.25,sz-.62);
  var sw=new THREE.Mesh(new THREE.TorusGeometry(.17,.024,6,14),dkM);sw.position.set(sx,sy+.42,sz-.42);sw.rotation.x=-.5;bd.add(sw);
  // motorista (aparece na vista externa)
  var drv=null;
  if(!pol){
    var sk2=function(o){o.skinning=true;return new THREE.MeshLambertMaterial(o);};
    var dsh=sk2({color:0x4b5d2a}),dsk=sk2({color:0xd9a77c}),dbt=sk2({color:0x1b1a18}),dhr=sk2({color:0x2a1d12}),dpt=sk2({color:0x3a3f4a}),djk=sk2({color:0x3f5024});
    var DH=mkHuman([dsh,dsk,dbt,dsk,dhr,djk,dpt],.8);
    DH.g.scale.setScalar(.74);DH.g.position.set(sx,sy-.457,sz+.13);
    DH.body.position.y=-.2;DH.up.rotation.x=-.06;
    DH.hip[0].rotation.x=DH.hip[1].rotation.x=1.5;DH.kn[0].rotation.x=DH.kn[1].rotation.x=-1.5;
    DH.sh[0].rotation.set(1.115,0,-.018);DH.sh[1].rotation.set(1.114,0,.019);DH.el[0].rotation.x=DH.el[1].rotation.x=.63;
    DH.gn.visible=false;drv=DH.g;
    drv.visible=false;bd.add(drv);
  }
  var c={key:key,D:D,g:g,bd:bd,x:x,z:z,yaw:yaw,v:0,steer:0,pitch:0,roll:0,y:gh(x,z),doors:doors,wh:wh,sir:sir,pol:pol,drv:drv,
    hw:D.bb[3]+.02,hl:(D.bb[5]-D.bb[2])/2,zc:(D.bb[5]+D.bb[2])/2,wb:Math.abs(D.wheels[0].c[2]-D.wheels[1].c[2]),
    vmax:pol?21:25,acc:pol?10:13,bump:0,dq:[],fl:0,seat:[null,null],crew:[],want:[],st:'parked',bt:0,tx:x,tz:z,stk:0,rev:0,rdir:1,hcd:0,hp:100,burn:0,bt2:0,dead:false,fire:0,smk:0,fxT:0,defs:defs,bmat:bmat,gm2:gm2,vm0:pol?21:25,ey:0,vy:0,rpx:0,rpz:0,sx:0,sz:0,dcd:0,dp:0,gc:0,pi:-1,pth:null,pti:1,pthT:0,pthX:0,pthZ:0,sd:Math.random()*100};
  g.position.set(x,c.y,z);g.rotation.set(0,yaw,0);
  cars.push(c);return c;
}
function ensureCJDrv(c){
  if(!c||c.cjd||!(window.CJ&&CJ.ready))return;
  try{var A=CJ.make(),s=c.D.seat;A.av.scale.setScalar(.88);A.av.position.set(s[0],s[1]-.49,s[2]-.04);
    if(c.drv)c.bd.remove(c.drv);c.bd.add(A.av);c.drv=A.av;c.cjd=A.cj;A.av.visible=false;}catch(er){console.error('CJ drv',er);}
}
function carWorld(c,lx,lz,o){var s=Math.sin(c.yaw),co=Math.cos(c.yaw);o.x=c.x+lx*co+lz*s;o.z=c.z-lx*s+lz*co;}
function carBoxD(c,x,z){ // distância (m) do ponto até a caixa do carro
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),dx=x-c.x,dz=z-c.z,lx=dx*co-dz*s,lz=dx*s+dz*co-c.zc;
  var qx=Math.max(-c.hw,Math.min(lx,c.hw)),qz=Math.max(-c.hl,Math.min(lz,c.hl));return Math.hypot(lx-qx,lz-qz);
}
function carPush(c,o,m){ // empurra o (círculo de raio m) para fora da caixa orientada do carro
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),dx=o.x-c.x,dz=o.z-c.z;
  if(Math.abs(dx)>4.5||Math.abs(dz)>4.5)return false;
  var lx=dx*co-dz*s,lz=dx*s+dz*co-c.zc,hx=c.hw,hz=c.hl;
  var qx=Math.max(-hx,Math.min(lx,hx)),qz=Math.max(-hz,Math.min(lz,hz)),ex=lx-qx,ez=lz-qz,d=Math.hypot(ex,ez),nx,nz;
  if(d>=m)return false;
  if(d>1e-4){nx=lx-ex+ex/d*m;nz=lz-ez+ez/d*m;}
  else{var px=hx-Math.abs(lx),pz=hz-Math.abs(lz);if(px<pz){nx=(lx>=0?1:-1)*(hx+m);nz=lz;}else{nx=lx;nz=(lz>=0?1:-1)*(hz+m);}}
  nz+=c.zc;o.x=c.x+nx*co+nz*s;o.z=c.z-nx*s+nz*co;return true;
}
function inCar(c,p){
  if(Math.abs(p.x-c.x)>3.2||Math.abs(p.z-c.z)>3.2||p.y<c.y+.18||p.y>c.y+1.45)return false;
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),dx=p.x-c.x,dz=p.z-c.z,lx=dx*co-dz*s,lz=dx*s+dz*co-c.zc;
  return Math.abs(lx)<c.hw&&Math.abs(lz)<c.hl;
}
// tiro inimigo no carro do jogador: -1 passa por cima do capô/porta-malas, 0 lataria (dano no carro),
// 1 vidro e passa perto do jogador (dano no jogador), 2 vidro mas errou o jogador
function glassHit(c,p,v){
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),dx=p.x-c.x,dz=p.z-c.z,lz=dx*s+dz*co,ly=p.y-c.y,sz=c.D.seat[2];
  var cab=lz>sz-1.0&&lz<sz+1.55;
  if(ly>.8&&!cab)return -1;
  if(ly<=.8||!cab)return 0;
  var l=Math.hypot(v.x,v.y,v.z)||1,ux=v.x/l,uy=v.y/l,uz=v.z/l,best=9,ys=[c.y+c.D.seat[1]+.5,c.y+c.D.seat[1]+.1];
  carWorld(c,c.D.seat[0],sz,ctmp);
  for(var i=0;i<2;i++){var wx=ctmp.x-p.x,wy=ys[i]-p.y,wz=ctmp.z-p.z,pr=wx*ux+wy*uy+wz*uz;if(pr<-.3)continue;var dq=Math.hypot(wx-ux*pr,wy-uy*pr,wz-uz*pr);if(dq<best)best=dq;}
  return best<.6?1:2;
}
function carShot(c,p,b){
  if(c.pol&&!c.dead&&p.y>c.y+.78){for(var i=0;i<2;i++){var e=c.seat[i];if(e&&!e.dead&&Math.hypot(e.x-p.x,e.z-p.z)<.8){hitEnemy(e,b.d,b.v.clone().normalize(),p.y);return 3;}}}
  carBullet(c,p,b);
  return 1;
}
function carNear(c,o,m){return carBoxD(c,o.x,o.z)<m;}
function carBlocked(px,pz,r,self){
  if(!SF.inside(px,pz))return true;
  for(var i=0;i<colliders.length;i++){var k=colliders[i];if(k.hi)continue;var rr=k.r+r+.5;if(Math.abs(k.x-px)>rr||Math.abs(k.z-pz)>rr)continue;if(dk(k,px,pz)<r)return true;}
  for(var j=0;j<cars.length;j++){var o=cars[j];if(o!==self&&Math.hypot(o.x-px,o.z-pz)<2.4)return true;}
  return false;
}
function ptBlocked(x,z,r){
  if(!SF.inside(x,z))return true;
  for(var i=0;i<colliders.length;i++){var k=colliders[i];if(k.hi)continue;if(dk(k,x,z)<r)return true;}
  return false;
}
function carCollide(c){
  var hit=0,sx=0,sz=0,i,k,s,ox,oz,dx,dz,rr;
  for(s=0;s<3;s++){
    carWorld(c,0,CZ[s],ctmp);ox=ctmp.x;oz=ctmp.z;
    for(i=0;i<colliders.length;i++){k=colliders[i];if(k.hi)continue;rr=k.r+3;if(Math.abs(k.x-ox)>rr||Math.abs(k.z-oz)>rr)continue;pushK(k,ctmp,1.0);}
    dx=ctmp.x-ox;dz=ctmp.z-oz;
    if(dx||dz){c.x+=dx;c.z+=dz;sx+=dx;sz+=dz;hit=1;}
  }
  if(hit){var sl=Math.hypot(sx,sz);if(sl>0){var cf=Math.abs((-sx*Math.sin(c.yaw)-sz*Math.cos(c.yaw))/sl),ab=Math.abs(c.v);c.v*=1-.7*cf;if(ab>7&&cf>.3){c.bump=Math.min(1,ab/22);sndThud(c);carWall(c,ab,cf,sx,sz);}}}
}
function carVsCar(a,b){
  var hit=0,mx=0,mz=0;
  for(var i=0;i<3;i++)for(var j=0;j<3;j++){
    carWorld(a,0,CZ[i],ctmp);carWorld(b,0,CZ[j],ctmp2);
    var dx=ctmp2.x-ctmp.x,dz=ctmp2.z-ctmp.z,d=Math.hypot(dx,dz);
    if(d<2.0&&d>.001){var p=(2-d)/2;dx/=d;dz/=d;a.x-=dx*p;a.z-=dz*p;b.x+=dx*p;b.z+=dz*p;a.v*=.96;b.v*=.96;if(!hit){hit=1;mx=(ctmp.x+ctmp2.x)/2;mz=(ctmp.z+ctmp2.z)/2;}}
  }
  if(hit)carBump(a,b,mx,mz);
}
function carPhys(c,dt,th,st,hb2){
  var v=c.v,ab=Math.abs(v);
  if(th>.05){if(v<-.3)v+=30*dt;else v+=th*c.acc*dt*Math.max(.12,1-v/c.vmax);}
  else if(th<-.05){if(v>.3)v-=30*dt;else v-=(-th)*10*dt*Math.max(.15,1-(-v)/8);}
  else if(!hb2){v-=v*Math.min(1,.7*dt);if(Math.abs(v)<.12)v=0;}
  if(hb2){var dd=32*dt;if(v>dd)v-=dd;else if(v<-dd)v+=dd;else v=0;}
  v-=Math.sin(c.pitch)*9.8*dt*.7;
  v=Math.max(-8,Math.min(c.vmax,v));
  var sm=.58/(1+ab*.14);
  c.steer+=(-st*sm-c.steer)*Math.min(1,dt*8);
  c.yaw+=v/c.wb*Math.tan(c.steer)*dt;
  c.v=v;
  c.x+=-Math.sin(c.yaw)*v*dt;c.z+=-Math.cos(c.yaw)*v*dt;
  carCollide(c);
  var cx0=c.x,cz0=c.z;SF.clamp(c);
  if(cx0!==c.x||cz0!==c.z)c.v*=1-Math.min(1,dt*7);
}
function updCarTr(c,dt){
  var hw2=.7,hz=c.wb/2,a,b,d,e;
  carWorld(c,-hw2,-hz,ctmp);a=gh(ctmp.x,ctmp.z);carWorld(c,hw2,-hz,ctmp);b=gh(ctmp.x,ctmp.z);
  carWorld(c,-hw2,hz,ctmp);d=gh(ctmp.x,ctmp.z);carWorld(c,hw2,hz,ctmp);e=gh(ctmp.x,ctmp.z);
  var fr=(a+b)/2,rr=(d+e)/2,lf=(a+d)/2,rt=(b+e)/2,k=Math.min(1,dt*10);
  c.pitch+=(Math.atan2(fr-rr,c.wb)-c.pitch)*k;c.roll+=(Math.atan2(rt-lf,hw2*2)-c.roll)*k;
  c.y+=((fr+rr)/2-c.y)*Math.min(1,dt*14);
  c.bump*=Math.exp(-dt*6);
  var ey=0,rx=0,rz=0,lift=0;
  if(c.dead){
    // carcaça: lançada pela explosão, capota e assenta
    c.vy-=17*dt;c.ey+=c.vy*dt;c.rpx+=c.sx*dt;c.rpz+=c.sz*dt;
    if(c.ey<=0){
      c.ey=0;
      if(c.vy<-3.5){c.vy=-c.vy*.33;c.sx*=.55;c.sz*=.55;c.bump=1;sndThud(c);}
      else{
        c.vy=0;c.sx*=Math.exp(-dt*4);c.sz*=Math.exp(-dt*4);
        var tz=Math.round(c.rpz/Math.PI)*Math.PI,tx=Math.round(c.rpx/Math.PI)*Math.PI;
        c.rpz+=(tz-c.rpz)*Math.min(1,dt*3);c.rpx+=(tx-c.rpx)*Math.min(1,dt*3);
      }
    }
    ey=c.ey;rx=c.rpx;rz=c.rpz;lift=1.15*((1-Math.cos(rz))/2+(1-Math.cos(rx))/2);
  }
  c.g.position.set(c.x,c.y+ey+lift,c.z);
  c.g.rotation.set(c.pitch+rx+(c.dead?0:c.bump*.03*Math.sin(sirT*40)),c.yaw,c.roll+rz,'YXZ');
  c.bd.position.y=c.dead?0:c.bump*.04*Math.sin(sirT*55);
}
function runOver(c){
  if(Math.abs(c.v)<5)return;
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),sg=c.v>0?1:-1;
  for(var i=0;i<enemies.length;i++){
    var e=enemies[i];if(e.dead||e.pcm)continue;
    var dx=e.x-c.x,dz=e.z-c.z,lx=dx*co-dz*s,lz=dx*s+dz*co-c.zc;
    if(Math.abs(lx)<c.hw+.35&&Math.abs(lz)<c.hl+.35){
      var fx=-s*sg,fz=-co*sg;e.vx=fx*Math.abs(c.v);e.vz=fz*Math.abs(c.v);
      hitEnemy(e,99,new THREE.Vector3(fx,.35,fz).normalize(),1.2);c.v*=.93;
    }
  }
}
function polHit(c,dt){
  c.hcd-=dt;
  if(vm!=='foot'||P.dead||Math.abs(c.v)<3||c.hcd>0)return;
  var o={x:P.x,z:P.z};
  if(carPush(c,o,.6)){c.hcd=.9;hurt(Math.min(50,8+Math.abs(c.v)*2.2),P.gy+1);}
}
function closeLater(c,sd,t){c.dq.push({s:sd,t:t});}

// ---------- efeitos, dano, amassados e explosão dos carros ----------
var POL_KILLS=3,shk=0,FXP2=[],FXA=[],DEB=[];
var FXG2=new THREE.IcosahedronGeometry(1,0);
(function(){for(var i=0;i<110;i++){var m=new THREE.Mesh(FXG2,new THREE.MeshBasicMaterial({color:0xffffff,transparent:true,opacity:1,depthWrite:false}));m.visible=false;m.frustumCulled=false;scene.add(m);FXP2.push(m);}})();
function fxSpawn(k,x,y,z,vx,vy,vz,life,s0,s1,col){
  var m=FXP2.pop();if(!m)return;
  m.visible=true;m.position.set(x,y,z);m.scale.setScalar(s0);m.material.color.setHex(col);m.material.opacity=1;
  FXA.push({m:m,k:k,vx:vx,vy:vy,vz:vz,l:life,L:life,s0:s0,s1:s1});
}
function fxStep(dt){
  for(var i=FXA.length-1;i>=0;i--){
    var f=FXA[i],m=f.m,p=m.position;f.l-=dt;
    if(f.l<=0){m.visible=false;FXP2.push(m);FXA.splice(i,1);continue;}
    var u=1-f.l/f.L;
    p.x+=f.vx*dt;p.y+=f.vy*dt;p.z+=f.vz*dt;
    m.scale.setScalar(f.s0+(f.s1-f.s0)*u);
    if(f.k===0){f.vy+=2.5*dt;m.material.color.setHex(u<.3?0xffd24a:(u<.65?0xff7a1a:0xa8280a));m.material.opacity=1-u*.85;}
    else if(f.k===1){f.vy+=.6*dt;f.vx*=1-dt*.5;f.vz*=1-dt*.5;m.material.opacity=Math.min(1,u*10)*.62*(1-u);}
    else if(f.k===2){f.vy-=15*dt;var gy=gh(p.x,p.z)+.05;if(p.y<gy){p.y=gy;f.vy*=-.35;f.vx*=.6;f.vz*=.6;}m.material.opacity=1-u*u;}
    else{m.material.opacity=1-u*u;}
  }
}
function debAdd(o,vx,vy,vz,wx,wy,wz){
  DEB.push({o:o,vx:vx,vy:vy,vz:vz,wx:wx,wy:wy,wz:wz,l:50,rest:0});
  if(DEB.length>26){var q=DEB.shift();scene.remove(q.o);}
}
function debStep(dt){
  for(var i=DEB.length-1;i>=0;i--){
    var d=DEB[i],o=d.o,p=o.position;d.l-=dt;
    if(d.l<=0){scene.remove(o);DEB.splice(i,1);continue;}
    if(d.rest)continue;
    d.vy-=16*dt;p.x+=d.vx*dt;p.y+=d.vy*dt;p.z+=d.vz*dt;
    o.rotation.x+=d.wx*dt;o.rotation.y+=d.wy*dt;o.rotation.z+=d.wz*dt;
    var gy=gh(p.x,p.z)+.18;
    if(p.y<gy){p.y=gy;
      if(d.vy<-2.5){d.vy*=-.32;d.vx*=.55;d.vz*=.55;d.wx*=.6;d.wy*=.6;d.wz*=.6;}
      else{d.vy=0;d.vx*=.8;d.vz*=.8;d.wx*=.7;d.wz*=.7;if(Math.abs(d.vx)+Math.abs(d.vz)<.2)d.rest=1;}
    }
  }
}
// --- amassados: deforma os vértices da lataria perto do ponto de impacto (coords locais do carro) ---
function dentPrep(c){
  if(c.dp)return;c.dp=1;
  for(var i=0;i<c.defs.length;i++){
    var d=c.defs[i],g=d.g,pa=g.attributes.position,n=pa.count,k;
    d.o=new Float32Array(pa.array);
    var na=g.attributes.normal.array,nf=new Float32Array(n*3);
    for(k=0;k<n*3;k++)nf[k]=na[k]/127;
    g.setAttribute('normal',new THREE.BufferAttribute(nf,3));
    if(d.col){var cl=new Float32Array(n*3);for(k=0;k<n*3;k++)cl[k]=1;g.setAttribute('color',new THREE.BufferAttribute(cl,3));}
  }
  c.bmat.vertexColors=true;c.bmat.needsUpdate=true;
}
function dentAt(c,px,py,pz,dx,dy,dz,R,dep){
  dentPrep(c);
  var hs=Math.hypot(dx,dy,dz)||1;dx/=hs;dy/=hs;dz/=hs;
  for(var i=0;i<c.defs.length;i++){
    var d=c.defs[i];if(d.dead)continue;
    var g=d.g,pa=g.attributes.position,A=pa.array,O=d.o,N=g.attributes.normal.array,n=pa.count,
        ox=d.off?d.off.x:0,oy=d.off?d.off.y:0,oz=d.off?d.off.z:0,CL=d.col?g.attributes.color.array:null,ch=0;
    for(var v=0;v<n;v++){
      var j=v*3,x=A[j]+ox,y=A[j+1]+oy,z=A[j+2]+oz,ex=x-px,ey=y-py,ez=z-pz,dd=Math.sqrt(ex*ex+ey*ey+ez*ez);
      if(dd>=R)continue;
      var w=1-dd/R;w=w*w*(3-2*w);
      var rn=Math.sin(v*12.9898+c.sd)*43758.5453;rn-=Math.floor(rn);
      var m=dep*w*(.55+.9*rn);
      var nx=A[j]+dx*m,ny=A[j+1]+dy*m-m*.2,nz=A[j+2]+dz*m;
      var tx=nx-O[j],ty=ny-O[j+1],tz=nz-O[j+2],tl=Math.sqrt(tx*tx+ty*ty+tz*tz);
      if(tl>.75){var k2=.75/tl;nx=O[j]+tx*k2;ny=O[j+1]+ty*k2;nz=O[j+2]+tz*k2;}
      A[j]=nx;A[j+1]=ny<.12?.12:ny;A[j+2]=nz;ch=1;
      if(CL){var sh=1-.5*w;CL[j]*=sh;CL[j+1]*=sh;CL[j+2]*=sh;if(CL[j]<.28)CL[j]=CL[j+1]=CL[j+2]=.28;}
      N[j]+=(rn-.5)*1.3*w;N[j+1]+=(((rn*7)%1)-.5)*1.3*w;N[j+2]+=(((rn*13)%1)-.5)*1.3*w;
      var nl=Math.sqrt(N[j]*N[j]+N[j+1]*N[j+1]+N[j+2]*N[j+2])||1;N[j]/=nl;N[j+1]/=nl;N[j+2]/=nl;
    }
    if(ch){pa.needsUpdate=true;g.attributes.normal.needsUpdate=true;if(CL)g.attributes.color.needsUpdate=true;}
  }
}
function popDoor(c,k,boom){
  var d=c.doors[k];if(!d||d.gone)return;
  d.gone=true;
  for(var i=0;i<c.defs.length;i++)if(c.defs[i].off===d.g.position)c.defs[i].dead=1;
  c.g.updateMatrixWorld(true);scene.attach(d.g);
  var sg=k==='L'?-1:1,s=Math.sin(c.yaw),co=Math.cos(c.yaw),f=boom?1.6:1;
  debAdd(d.g,(sg*co*(3+Math.random()*3)-Math.sin(c.yaw)*c.v*.5)*f,(3+Math.random()*4)*f,(-sg*s*(3+Math.random()*3)-Math.cos(c.yaw)*c.v*.5)*f,(Math.random()-.5)*8,(Math.random()-.5)*8,(Math.random()-.5)*8);
}
function popWheel(c,j){
  var w=c.wh[j];if(!w||w.gone)return;w.gone=true;
  c.g.updateMatrixWorld(true);scene.attach(w.s);
  var a=Math.random()*6.28;
  debAdd(w.s,Math.sin(a)*(4+Math.random()*5),5+Math.random()*5,Math.cos(a)*(4+Math.random()*5),(Math.random()-.5)*12,(Math.random()-.5)*4,(Math.random()-.5)*12);
}
function igniteCar(c){
  if(c.dead||c.burn)return;
  c.burn=1;c.bt2=4+Math.random()*3;
  if(c===myCar&&vm==='drive')toast('🔥 O carro vai explodir! SAIA!');
}
function carHit(c,dmg,px,py,pz,dx,dy,dz){
  if(c.dead||dmg<=0)return;
  c.hp-=dmg;
  if(dmg>=1.4)dentAt(c,px,py,pz,dx,dy,dz,Math.min(1.5,.5+dmg*.035),Math.min(.5,.035+dmg*.0105));
  if(dmg>=20&&Math.abs(px)>c.hw*.55&&Math.random()<.55)popDoor(c,px<0?'L':'R',false);
  if(c.hp<45)c.vmax=c.vm0*(.55+.45*Math.max(0,c.hp)/45);
  if(c.hp<60&&!c.gc){c.gc=1;c.gm2.color.setHex(0xe4ecf1);c.gm2.opacity=.7;}
  if(c.hp<=0)igniteCar(c);
  if(c.hp<=-60)boomCar(c);
}
function hitFrom(c,mx,mz,dmg){
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),dx=mx-c.x,dz=mz-c.z,lx=dx*co-dz*s,lz=dx*s+dz*co-c.zc;
  var nl=Math.hypot(lx,lz)||1,t=Math.min(3,1/Math.max(Math.abs(lx)/c.hw,Math.abs(lz)/c.hl,.001));
  carHit(c,dmg,lx*t,.7,c.zc+lz*t,-lx/nl,-.05,-lz/nl);
}
function carBump(a,b,mx,mz){
  var ax=-Math.sin(a.yaw)*a.v,az=-Math.cos(a.yaw)*a.v,bx=-Math.sin(b.yaw)*b.v,bz=-Math.cos(b.yaw)*b.v,rel=Math.hypot(ax-bx,az-bz);
  if(rel<6||(a.dcd>0&&b.dcd>0))return;
  var dmg=(rel-5)*1.8;
  hitFrom(a,mx,mz,dmg);hitFrom(b,mx,mz,dmg);
  a.dcd=b.dcd=.25;a.bump=Math.max(a.bump,Math.min(1,rel/20));b.bump=Math.max(b.bump,Math.min(1,rel/20));sndThud(a);
}
function carWall(c,ab,cf,sx,sz){
  var dmg=(ab-6)*(.5+cf)*2.3;if(dmg<2.5||c.dcd>0)return;c.dcd=.18;
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),nl=Math.hypot(sx,sz)||1,pxl=(sx*co-sz*s)/nl,pzl=(sx*s+sz*co)/nl;
  var t=Math.min(3,1/Math.max(Math.abs(pxl)/c.hw,Math.abs(pzl)/c.hl,.001));
  carHit(c,dmg,-pxl*t,.7,c.zc-pzl*t,pxl,-.1,pzl);
}
function carBullet(c,p,b){
  if(c.dead)return;
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw),dx=p.x-c.x,dz=p.z-c.z,lx=dx*co-dz*s,lz=dx*s+dz*co-c.zc,ly=p.y-c.y;
  var l=Math.hypot(b.v.x,b.v.y,b.v.z)||1,vx=b.v.x/l,vy=b.v.y/l,vz=b.v.z/l;
  var dmg=b.d*3.2;if(lz>c.hl*.55&&ly<.75)dmg*=2.2; // tanque de gasolina
  carHit(c,dmg,lx,ly,lz+c.zc,vx*co-vz*s,vy,vx*s+vz*co);
}
function sndBoom(c){
  if(!AC)return;
  try{
    var d=Math.hypot(c.x-P.x,c.z-P.z);if(d>120)return;var vol=Math.max(.12,1-d/120);
    var T=AC.currentTime,len=(AC.sampleRate*1.6)|0,buf=AC.createBuffer(1,len,AC.sampleRate),da=buf.getChannelData(0),lp=0,i;
    for(i=0;i<len;i++){lp+=((Math.random()*2-1)-lp)*.12;da[i]=lp*Math.pow(1-i/len,2.2);}
    var s=AC.createBufferSource(),g=AC.createGain();s.buffer=buf;g.gain.value=1.6*vol;s.connect(g);g.connect(AC.destination);s.start(T);
    var o=AC.createOscillator(),g2=AC.createGain();o.type='sine';o.frequency.setValueAtTime(95,T);o.frequency.exponentialRampToValueAtTime(26,T+.7);
    g2.gain.setValueAtTime(.9*vol,T);g2.gain.exponentialRampToValueAtTime(.001,T+.9);o.connect(g2);g2.connect(AC.destination);o.start(T);o.stop(T+.95);
  }catch(e){}
}
function ejectPlayer(c){
  seq=null;
  carWorld(c,-(c.hw+1.6),c.D.seat[2],ctmp);P.x=ctmp.x;P.z=ctmp.z;
  if(ptBlocked(P.x,P.z,.5)){carWorld(c,(c.hw+1.6),c.D.seat[2],ctmp);P.x=ctmp.x;P.z=ctmp.z;}
  P.gy=gh(P.x,P.z);setVM('foot');
  cam.position.set(P.x,P.gy+1.7,P.z);cam.rotation.set(P.pitch,P.yaw,0,'YXZ');
}
function boomCar(c){
  if(c.dead)return;
  c.dead=true;c.burn=0;c.hp=-100;c.v*=.4;c.fire=45;c.smk=75;c.fxT=0;
  var pf=Math.max(.5,ST.part||1),wx=c.x,wy=c.y+.8,wz=c.z,i,n;
  c.bmat.color.setHex(0x2b2724);c.gm2.color.setHex(0x101010);c.gm2.opacity=.88;
  for(i=0;i<c.sir.length;i++)if(c.sir[i])c.sir[i].material.color.setHex(0x111111);
  // bola de fogo, fogo, fumaça, faíscas
  fxSpawn(3,wx,wy,wz,0,.5,0,.5,.6,5.4,0xfff1a8);fxSpawn(3,wx,wy+.2,wz,0,1.2,0,.75,.4,4.2,0xffa030);
  n=Math.round(14*pf);for(i=0;i<n;i++)fxSpawn(0,wx+(Math.random()-.5)*2,wy+Math.random()*.8,wz+(Math.random()-.5)*2,(Math.random()-.5)*7,2+Math.random()*5,(Math.random()-.5)*7,.7+Math.random()*.6,.9,2.5,0xffd24a);
  n=Math.round(10*pf);for(i=0;i<n;i++)fxSpawn(1,wx+(Math.random()-.5)*2,wy+.5,wz+(Math.random()-.5)*2,(Math.random()-.5)*4,2+Math.random()*3,(Math.random()-.5)*4,2.2+Math.random(),.8,3.6,0x2a2a2a);
  n=Math.round(12*pf);for(i=0;i<n;i++)fxSpawn(2,wx,wy,wz,(Math.random()-.5)*14,5+Math.random()*8,(Math.random()-.5)*14,1.1,.09,.09,0xffc040);
  // destroços: portas, rodas, capô, pedaços de lataria
  popDoor(c,'L',true);popDoor(c,'R',true);
  popWheel(c,Math.floor(Math.random()*4));popWheel(c,Math.floor(Math.random()*4));
  carWorld(c,0,-1.0,ctmp);
  var hood=new THREE.Mesh(new THREE.BoxGeometry(1.5,.07,1.1),c.bmat);hood.position.set(ctmp.x,c.y+.95,ctmp.z);hood.rotation.y=c.yaw;scene.add(hood);
  debAdd(hood,(Math.random()-.5)*8,7+Math.random()*5,(Math.random()-.5)*8,(Math.random()-.5)*10,(Math.random()-.5)*6,(Math.random()-.5)*10);
  for(i=0;i<5;i++){
    var ch=new THREE.Mesh(new THREE.BoxGeometry(.3+Math.random()*.4,.08,.25+Math.random()*.3),c.bmat);ch.position.set(wx,wy,wz);scene.add(ch);
    debAdd(ch,(Math.random()-.5)*12,5+Math.random()*7,(Math.random()-.5)*12,(Math.random()-.5)*14,(Math.random()-.5)*14,(Math.random()-.5)*14);
  }
  // o carro é lançado e capota
  c.vy=10+Math.random()*3;c.sx=(Math.random()-.5)*4;c.sz=(Math.random()-.5)*7;
  sndBoom(c);var dpl=Math.hypot(c.x-P.x,c.z-P.z);shk=Math.max(shk,Math.max(0,1-dpl/45)*.9);
  // quem estava dentro
  if(c===myCar&&(vm==='drive'||seq))ejectPlayer(c);
  for(i=0;i<2;i++){var se=c.seat[i];if(se&&!se.dead)hitEnemy(se,999,new THREE.Vector3(0,1,0),c.y+1.2);}
  // dano em área
  var R=9,dir=new THREE.Vector3();
  if(vm==='foot'&&!P.dead){var dp=Math.hypot(P.x-c.x,P.z-c.z);if(dp<R)hurt(Math.round(14+(1-dp/R)*70),P.gy+.2);}
  var es=enemies.slice();
  for(i=0;i<es.length;i++){var e=es[i];if(e.dead)continue;var de=Math.hypot(e.x-c.x,e.z-c.z);
    if(de<R+2){dir.set(e.x-c.x,.6,e.z-c.z).normalize();hitEnemy(e,6+(1-de/(R+2))*40,dir,gh(e.x,e.z)+1.2);}}
  for(i=0;i<cars.length;i++){var o=cars[i];if(o===c||o.dead)continue;var dc=Math.hypot(o.x-c.x,o.z-c.z);
    if(dc<11)hitFrom(o,c.x,c.z,10+(1-dc/11)*70);}
}
function carFx(c,dt){
  var dx=c.x-P.x,dz=c.z-P.z;if(dx*dx+dz*dz>10000)return;
  var pf=Math.max(.5,ST.part||1),x,z;
  if(c.dead){
    if(c.fire>0)c.fire-=dt;if(c.smk>0)c.smk-=dt;
    if(c.fire<=0&&c.smk<=0)return;
    c.fxT-=dt;if(c.fxT>0)return;c.fxT=.09/pf;
    carWorld(c,(Math.random()-.5)*1.2,(Math.random()-.5)*2.4,ctmp);x=ctmp.x;z=ctmp.z;
    var hy=c.y+c.ey+.7;
    if(c.fire>0)fxSpawn(0,x,hy,z,(Math.random()-.5)*.8,1.4+Math.random(),(Math.random()-.5)*.8,.55+Math.random()*.3,.7,.25,0xffd24a);
    if(c.smk>0&&Math.random()<.7)fxSpawn(1,x,hy+.5,z,(Math.random()-.5)*.6,1.6+Math.random()*1.2,(Math.random()-.5)*.6,2.2+Math.random(),.6,2.6,c.fire>0?0x1b1b1b:0x555555);
    return;
  }
  var st=(c.burn||c.hp<18)?2:(c.hp<45?1:0);if(!st)return;
  c.fxT-=dt;if(c.fxT>0)return;c.fxT=(st===2?.07:.15)/pf;
  carWorld(c,(Math.random()-.5)*.6,-1.15,ctmp);x=ctmp.x;z=ctmp.z;var y=c.y+.95;
  fxSpawn(1,x,y,z,(Math.random()-.5)*.4,1.3+Math.random(),(Math.random()-.5)*.4,1+Math.random()*.6,.22,1.1,st===2?0x151515:0x9a9a9a);
  if(st===2)fxSpawn(0,x,y-.1,z,(Math.random()-.5)*.5,1.3+Math.random()*.6,(Math.random()-.5)*.5,.5,.4,.12,0xffd24a);
}
// ---------- navegação (A*) para as viaturas: conhecem as estruturas do mapa ----------
var NV={s:2,n:330,o:-330,b:null,g:null,pr:null,vis:null,cl:null,st:0};
function navBuild(){
  var n=NV.n,s=NV.s,o=NV.o;NV.b=new Uint8Array(n*n);
  NV.g=new Float32Array(n*n);NV.pr=new Int32Array(n*n);NV.vis=new Int32Array(n*n);NV.cl=new Int32Array(n*n);
  for(var iz=0;iz<n;iz++)for(var ix=0;ix<n;ix++){
    var x=o+(ix+.5)*s,z=o+(iz+.5)*s,bl=0;
    if(!SF.inside(x,z))bl=1;
    else{
      var gx=Math.floor(x/GS),gz=Math.floor(z/GS);
      for(var a=gx-1;a<=gx+1&&!bl;a++)for(var b2=gz-1;b2<=gz+1&&!bl;b2++){
        var L=grid[(a+128)*512+b2+128];if(!L)continue;
        for(var q=0;q<L.length;q++){var k=L[q];if(k.hi)continue;if(dk(k,x,z)<2.05){bl=1;break;}}
      }
    }
    NV.b[iz*n+ix]=bl;
  }
}
function navBl(x,z){var n=NV.n,ix=Math.floor((x-NV.o)/NV.s),iz=Math.floor((z-NV.o)/NV.s);if(ix<0||iz<0||ix>=n||iz>=n)return 1;return NV.b[iz*n+ix];}
function navLos(ax,az,bx,bz){var d=Math.hypot(bx-ax,bz-az),n=Math.ceil(d/.8);for(var i=1;i<=n;i++){var u=i/n;if(navBl(ax+(bx-ax)*u,az+(bz-az)*u))return false;}return true;}
function roadAt(x,z){return SF.road(x,z)||SF.road(x+1.4,z)||SF.road(x-1.4,z)||SF.road(x,z+1.4)||SF.road(x,z-1.4);}
function navRoadLos(ax,az,bx,bz){var d=Math.hypot(bx-ax,bz-az),n=Math.ceil(d/.8);for(var i=1;i<=n;i++){var u=i/n,x=ax+(bx-ax)*u,z=az+(bz-az)*u;if(navBl(x,z))return false;if(!roadAt(x,z)&&Math.hypot(x-ax,z-az)>7&&Math.hypot(x-bx,z-bz)>7)return false;}return true;}
function navPathA(x0,z0,x1,z1){
  if(!NV.b)return null;
  var n=NV.n,s=NV.s,o=NV.o,B=NV.b;
  if(!NV.rd){NV.rd=new Uint8Array(n*n);for(var rz=0;rz<n;rz++)for(var rx=0;rx<n;rx++)NV.rd[rz*n+rx]=roadAt(o+(rx+.5)*s,o+(rz+.5)*s)?1:0;}
  function cc(v){return Math.max(0,Math.min(n-1,Math.floor((v-o)/s)));}
  function nearest(ix,iz){
    if(!B[iz*n+ix])return [ix,iz];
    for(var r=1;r<12;r++)for(var dz=-r;dz<=r;dz++)for(var dx=-r;dx<=r;dx++){
      if(Math.max(Math.abs(dx),Math.abs(dz))!==r)continue;
      var a=ix+dx,b=iz+dz;if(a<0||b<0||a>=n||b>=n)continue;if(!B[b*n+a])return [a,b];
    }
    return null;
  }
  var S=nearest(cc(x0),cc(z0)),G=nearest(cc(x1),cc(z1));if(!S||!G)return null;
  var gx=G[0],gz=G[1],si=S[1]*n+S[0],gi=gz*n+gx,st=++NV.st,HI=[],HK=[];
  function push(i,k){HI.push(i);HK.push(k);var c=HI.length-1;while(c>0){var p=(c-1)>>1;if(HK[p]<=HK[c])break;var ti=HI[p],tk=HK[p];HI[p]=HI[c];HK[p]=HK[c];HI[c]=ti;HK[c]=tk;c=p;}}
  function pop(){
    var top=HI[0],li=HI.pop(),lk=HK.pop();
    if(HI.length){HI[0]=li;HK[0]=lk;var c=0,L=HI.length;
      for(;;){var l=2*c+1,r=l+1,m=c;if(l<L&&HK[l]<HK[m])m=l;if(r<L&&HK[r]<HK[m])m=r;if(m===c)break;var ti=HI[m],tk=HK[m];HI[m]=HI[c];HK[m]=HK[c];HI[c]=ti;HK[c]=tk;c=m;}}
    return top;
  }
  NV.g[si]=0;NV.vis[si]=st;NV.pr[si]=-1;push(si,0);
  var it=0,found=false,dx,dz;
  while(HI.length&&it++<30000){
    var cur=pop();if(NV.cl[cur]===st)continue;NV.cl[cur]=st;
    if(cur===gi){found=true;break;}
    var cx=cur%n,cz=(cur-cx)/n;
    for(dz=-1;dz<=1;dz++)for(dx=-1;dx<=1;dx++){
      if(!dx&&!dz)continue;
      var a=cx+dx,b=cz+dz;if(a<0||b<0||a>=n||b>=n)continue;
      var ni=b*n+a;if(B[ni]||NV.cl[ni]===st)continue;
      if(dx&&dz&&(B[cz*n+a]||B[b*n+cx]))continue;
      var ng=NV.g[cur]+(dx&&dz?1.414:1)*(NV.rd[ni]?1:3.5);
      if(NV.vis[ni]!==st||ng<NV.g[ni]){NV.vis[ni]=st;NV.g[ni]=ng;NV.pr[ni]=cur;push(ni,ng+Math.hypot(a-gx,b-gz)*1.05);}
    }
  }
  if(!found)return null;
  var pts=[],c2=gi;
  while(c2>=0){var qx=c2%n,qz=(c2-qx)/n;pts.push({x:o+(qx+.5)*s,z:o+(qz+.5)*s});c2=NV.pr[c2];}
  pts.reverse();
  pts[0]={x:x0,z:z0};if(!navBl(x1,z1))pts[pts.length-1]={x:x1,z:z1};
  var res=[pts[0]],i0=0;
  while(i0<pts.length-1){var j=pts.length-1;while(j>i0+1&&!navRoadLos(pts[i0].x,pts[i0].z,pts[j].x,pts[j].z))j--;res.push(pts[j]);i0=j;}
  return res;
}
// ---------- navegação de pessoas (A* fino 0,5 m): zumbis, soldados e policiais a pé ----------
// Eles "enxergam" a planta do mapa: contornam casas, árvores, pedras e muros, e só entram numa casa
// quando o alvo está lá dentro (a rota passa pela porta).
var PN={s:.6,n:1100,o:-330,R:.42,b:null,c:null,d:null,g:null,pr:null,vis:null,cl:null,st:0,hi:[],hk:[]},PNB=0,pIn=false;
function pnBuild(){
  var n=PN.n,s=PN.s,o=PN.o,R=PN.R,N=n*n,i,k,ix,iz;
  var B=PN.b=new Uint8Array(N);
  PN.g=new Float32Array(N);PN.pr=new Int32Array(N);PN.vis=new Int32Array(N);PN.cl=new Int32Array(N);
  for(i=0;i<colliders.length;i++){
    k=colliders[i];if(k.hi)continue;
    var hx=k.hx===undefined?k.r:k.hx,hz=k.hx===undefined?k.r:k.hz;
    var x0=Math.max(0,Math.floor((k.x-hx-R-o)/s)),x1=Math.min(n-1,Math.floor((k.x+hx+R-o)/s)),z0=Math.max(0,Math.floor((k.z-hz-R-o)/s)),z1=Math.min(n-1,Math.floor((k.z+hz+R-o)/s));
    for(iz=z0;iz<=z1;iz++)for(ix=x0;ix<=x1;ix++){if(B[iz*n+ix])continue;if(dk(k,o+(ix+.5)*s,o+(iz+.5)*s)<R)B[iz*n+ix]=1;}
  }
  for(iz=0;iz<n;iz++)for(ix=0;ix<n;ix++){var x=o+(ix+.5)*s,z=o+(iz+.5)*s;if(!SF.inside(x,z))B[iz*n+ix]=1;}
  // distância ao obstáculo mais próximo (chanfro 2/3): os carros usam para frear e desviar; custo extra perto de paredes
  var D=PN.d=new Uint8Array(N),C=PN.c=new Uint8Array(N),m;
  for(i=0;i<N;i++)D[i]=B[i]?0:60;
  for(iz=0;iz<n;iz++)for(ix=0;ix<n;ix++){i=iz*n+ix;if(!D[i])continue;m=D[i];
    if(ix>0)m=Math.min(m,D[i-1]+2);if(iz>0)m=Math.min(m,D[i-n]+2);
    if(ix>0&&iz>0)m=Math.min(m,D[i-n-1]+3);if(ix<n-1&&iz>0)m=Math.min(m,D[i-n+1]+3);D[i]=m;}
  for(iz=n-1;iz>=0;iz--)for(ix=n-1;ix>=0;ix--){i=iz*n+ix;if(!D[i])continue;m=D[i];
    if(ix<n-1)m=Math.min(m,D[i+1]+2);if(iz<n-1)m=Math.min(m,D[i+n]+2);
    if(ix<n-1&&iz<n-1)m=Math.min(m,D[i+n+1]+3);if(ix>0&&iz<n-1)m=Math.min(m,D[i+n-1]+3);D[i]=m;}
  for(i=0;i<N;i++)C[i]=(!B[i]&&D[i]<=3)?1:0;
}
function pnC(v){return Math.max(0,Math.min(PN.n-1,Math.floor((v-PN.o)/PN.s)));}
function pnBl(x,z){var n=PN.n,ix=Math.floor((x-PN.o)/PN.s),iz=Math.floor((z-PN.o)/PN.s);if(ix<0||iz<0||ix>=n||iz>=n)return 1;return PN.b[iz*n+ix];}
function pnClr(x,z){var n=PN.n,ix=Math.floor((x-PN.o)/PN.s),iz=Math.floor((z-PN.o)/PN.s);if(ix<0||iz<0||ix>=n||iz>=n)return 0;var d=PN.d[iz*n+ix];return d?d*.25+.1:0;}
function pnLos(ax,az,bx,bz){
  var d=Math.hypot(bx-ax,bz-az);if(d<1.2)return true;
  var n=Math.ceil(d/.25),i;for(i=2;i<=n-2;i++){var u=i/n;if(pnBl(ax+(bx-ax)*u,az+(bz-az)*u))return false;}return true;
}
function pnPath(x0,z0,x1,z1){
  if(!PN.b)pnBuild();
  var n=PN.n,B=PN.b,C=PN.c,G0=PN.g,PR=PN.pr,VS=PN.vis,CL=PN.cl,o=PN.o,s=PN.s;
  function nearest(ix,iz){
    if(!B[iz*n+ix])return [ix,iz];
    for(var r=1;r<16;r++)for(var dz=-r;dz<=r;dz++)for(var dx=-r;dx<=r;dx++){
      if(Math.max(Math.abs(dx),Math.abs(dz))!==r)continue;
      var a=ix+dx,b=iz+dz;if(a<0||b<0||a>=n||b>=n)continue;if(!B[b*n+a])return [a,b];
    }
    return null;
  }
  var S=nearest(pnC(x0),pnC(z0)),T=nearest(pnC(x1),pnC(z1));if(!S||!T)return null;
  var gx=T[0],gz=T[1],si=S[1]*n+S[0],gi=gz*n+gx,st=++PN.st,HI=PN.hi,HK=PN.hk;HI.length=0;HK.length=0;
  function push(i,k){HI.push(i);HK.push(k);var c=HI.length-1;while(c>0){var p=(c-1)>>1;if(HK[p]<=HK[c])break;var ti=HI[p],tk=HK[p];HI[p]=HI[c];HK[p]=HK[c];HI[c]=ti;HK[c]=tk;c=p;}}
  function pop(){
    var top=HI[0],li=HI.pop(),lk=HK.pop();
    if(HI.length){HI[0]=li;HK[0]=lk;var c=0,L=HI.length;
      for(;;){var l=2*c+1,r=l+1,m=c;if(l<L&&HK[l]<HK[m])m=l;if(r<L&&HK[r]<HK[m])m=r;if(m===c)break;var ti=HI[m],tk=HK[m];HI[m]=HI[c];HK[m]=HK[c];HI[c]=ti;HK[c]=tk;c=m;}}
    return top;
  }
  G0[si]=0;VS[si]=st;PR[si]=-1;push(si,0);
  var it=0,found=false,bestI=si,bestH=1e9,dx,dz;
  while(HI.length&&it++<9000){
    var cur=pop();if(CL[cur]===st)continue;CL[cur]=st;
    var cx=cur%n,cz=(cur-cx)/n,h0=Math.hypot(cx-gx,cz-gz);
    if(h0<bestH){bestH=h0;bestI=cur;}
    if(cur===gi){found=true;break;}
    for(dz=-1;dz<=1;dz++)for(dx=-1;dx<=1;dx++){
      if(!dx&&!dz)continue;
      var a=cx+dx,b=cz+dz;if(a<0||b<0||a>=n||b>=n)continue;
      var ni=b*n+a;if(B[ni]||CL[ni]===st)continue;
      if(dx&&dz&&(B[cz*n+a]||B[b*n+cx]))continue;
      var ng=G0[cur]+(dx&&dz?1.414:1)*(1+C[ni]*.5);
      if(VS[ni]!==st||ng<G0[ni]){VS[ni]=st;G0[ni]=ng;PR[ni]=cur;push(ni,ng+Math.hypot(a-gx,b-gz)*1.1);}
    }
  }
  var endI=found?gi:bestI;   // sem rota (alvo inalcançável): vai até o ponto alcançável mais próximo
  if(endI===si)return null;
  var pts=[],c2=endI;
  while(c2>=0){var qx=c2%n,qz=(c2-qx)/n;pts.push({x:o+(qx+.5)*s,z:o+(qz+.5)*s});c2=PR[c2];}
  pts.reverse();
  pts[0]={x:x0,z:z0};if(found&&!pnBl(x1,z1))pts[pts.length-1]={x:x1,z:z1};
  var res=[pts[0]],i0=0;
  while(i0<pts.length-1){var j=pts.length-1;while(j>i0+1&&!pnLos(pts[i0].x,pts[i0].z,pts[j].x,pts[j].z))j--;res.push(pts[j]);i0=j;}
  return res;
}
// ponto imediato para onde o NPC deve andar para chegar em (tx,tz): linha reta se estiver livre, senão segue a rota A*
function navWp(e,tx,tz,dt){
  var ex=e.x,ez=e.z,d=Math.hypot(tx-ex,tz-ez);
  if(!PN.b)pnBuild();
  if(d<1.3){e.np=null;return {x:tx,z:tz};}
  if(e.nwg>0){e.nwg-=dt;return {x:ex+e.nwx*3,z:ez+e.nwz*3};}   // destravar: dá uma guinada aleatória
  e.nlt=(e.nlt||0)-dt;e.nrt=(e.nrt||0)-dt;e.nct=(e.nct||0)-dt;
  if(e.nlt<=0){e.nlt=.1+Math.random()*.08;e.nlos=d<50&&pnLos(ex,ez,tx,tz);}
  e.nst=(e.nst||0)+dt;
  if(e.nst>.9){
    var mvd=Math.hypot(ex-(e.nsx===undefined?ex:e.nsx),ez-(e.nsz===undefined?ez:e.nsz));e.nsx=ex;e.nsz=ez;e.nst=0;
    if(mvd<.35){e.nrt=0;e.nct=0;e.nlos=false;e.nlt=.6;e.nbk=(e.nbk||0)+1;if(e.np&&e.ni<e.np.length-1)e.ni++;
      if(e.nbk>=2){e.nbk=0;var wa=Math.random()*6.283;e.nwx=Math.sin(wa);e.nwz=Math.cos(wa);e.nwg=.5;}}
    else e.nbk=0;
  }
  if(e.nlos){e.np=null;return {x:tx,z:tz};}
  if(!P.dead&&d>7&&Math.hypot(tx-P.x,tz-P.z)<2.5){var fw_=ffNext(ex,ez,d);if(fw_){e.np=null;return fw_;}}
  var far=!e.np||Math.hypot(tx-e.ngx,tz-e.ngz)>Math.max(2.5,d*.12);
  if(!e.np||e.nrt<=0||(far&&e.nct<=0)){
    if(PNB>0){PNB--;e.np=pnPath(ex,ez,tx,tz);e.ni=1;e.ngx=tx;e.ngz=tz;e.nrt=.9+Math.random()*.7;e.nct=.35;}
  }
  var pt=e.np;
  if(!pt||pt.length<2)return steerAll(e,tx,tz,null);
  var i=e.ni||1;while(i<pt.length-1&&Math.hypot(pt[i].x-ex,pt[i].z-ez)<.9)i++;e.ni=i;
  var bi=i;for(var q=Math.min(pt.length-1,i+3);q>i;q--){if(Math.hypot(pt[q].x-ex,pt[q].z-ez)<14&&pnLos(ex,ez,pt[q].x,pt[q].z)){bi=q;break;}}
  return pt[bi];
}
// ===== NAVEGAÇÃO: campos de fluxo (pessoas) e de rotas por ruas (viaturas) =====
var FF={n:0,s:1.2,o:0,b:null,d:null,pc:null,pn:null,hd:new Int32Array(16),tx:1e9,tz:1e9,t:99,need:30,cap:900,capNeed:35,ok:false};
function ffInit(){
  if(!PN.b)pnBuild();
  var n=PN.n>>1,s=PN.s*2,N=n*n,ix,iz,m=PN.n;FF.n=n;FF.s=s;FF.o=PN.o;FF.b=new Uint8Array(N);FF.d=new Uint16Array(N);FF.pc=new Int32Array(N*3);FF.pn=new Int32Array(N*3);
  for(iz=0;iz<n;iz++)for(ix=0;ix<n;ix++){var a=iz*2*m+ix*2;FF.b[iz*n+ix]=PN.b[a]|PN.b[a+1]|PN.b[a+m]|PN.b[a+m+1];}
}
function ffRun(tx,tz){
  if(!FF.b)ffInit();
  var n=FF.n,s=FF.s,o=FF.o,B=FF.b,D=FF.d,PC=FF.pc,PX=FF.pn,hd=FF.hd,i;
  D.fill(65535);hd.fill(-1);
  var sx=Math.floor((tx-o)/s),sz=Math.floor((tz-o)/s),si=-1,r,dx,dz;
  if(sx<0||sz<0||sx>=n||sz>=n)return false;
  for(r=0;r<8&&si<0;r++)for(dz=-r;dz<=r&&si<0;dz++)for(dx=-r;dx<=r;dx++){if(Math.max(Math.abs(dx),Math.abs(dz))!==r)continue;var a=sx+dx,b=sz+dz;if(a<0||b<0||a>=n||b>=n)continue;if(!B[b*n+a]){si=b*n+a;break;}}
  if(si<0)return false;
  var pool=0,cap=PC.length;
  function push(c,d){var k=d&15;if(pool>=cap)return;PC[pool]=c;PX[pool]=hd[k];hd[k]=pool++;}
  D[si]=0;push(si,0);
  var d=0,maxD=FF.cap,left=1,e,c,cx,cz,k,nd,ni,a2,b2;
  while(left>0&&d<=maxD){
    k=d&15;
    while(hd[k]>=0){
      e=hd[k];hd[k]=PX[e];left--;c=PC[e];if(D[c]!==d)continue;
      cx=c%n;cz=(c-cx)/n;
      for(dz=-1;dz<=1;dz++){b2=cz+dz;if(b2<0||b2>=n)continue;
        for(dx=-1;dx<=1;dx++){if(!dx&&!dz)continue;a2=cx+dx;if(a2<0||a2>=n)continue;ni=b2*n+a2;if(B[ni])continue;
          if(dx&&dz&&(B[cz*n+a2]||B[b2*n+cx]))continue;
          nd=d+(dx&&dz?14:10);if(nd<D[ni]){D[ni]=nd;push(ni,nd);left++;}}}
    }
    d++;
  }
  FF.tx=tx;FF.tz=tz;FF.t=0;FF.ok=true;return true;
}
function ffTick(dt){
  FF.t+=dt;
  if(P.dead||inMenu)return;
  if(!FF.ok||(FF.t>.5&&(Math.hypot(P.x-FF.tx,P.z-FF.tz)>2.5||FF.need>FF.capNeed))||FF.t>1.6){
    FF.capNeed=Math.max(35,FF.need);FF.cap=Math.min(4000,Math.round(FF.capNeed*8.3*1.5));ffRun(P.x,P.z);FF.need=30;}
}
function ffNext(ex,ez,d){
  if(!FF.ok)return null;
  var n=FF.n,s=FF.s,o=FF.o,B=FF.b,D=FF.d,cx=Math.floor((ex-o)/s),cz=Math.floor((ez-o)/s);
  if(cx<0||cz<0||cx>=n||cz>=n)return null;
  FF.need=Math.max(FF.need,d+25);
  var c=cz*n+cx,cd=D[c];
  if(cd===65535||B[c]){
    var bd=65535,bc=-1;for(var q=-1;q<=1;q++)for(var w=-1;w<=1;w++){var a=cx+w,b=cz+q;if(a<0||b<0||a>=n||b>=n)continue;var ci=b*n+a;if(D[ci]<bd){bd=D[ci];bc=ci;}}
    if(bc<0||bd===65535)return null;c=bc;cd=bd;cx=c%n;cz=(c-cx)/n;
  }
  var pts=[],steps=0,res=null;
  while(steps<9&&cd>0){
    var best=-1,bv=cd,x0=cx,z0=cz;
    for(var dz=-1;dz<=1;dz++){var b2=z0+dz;if(b2<0||b2>=n)continue;for(var dx=-1;dx<=1;dx++){if(!dx&&!dz)continue;var a2=x0+dx;if(a2<0||a2>=n)continue;var ni=b2*n+a2;if(B[ni]||D[ni]>=bv)continue;if(dx&&dz&&(B[z0*n+a2]||B[b2*n+x0]))continue;bv=D[ni];best=ni;}}
    if(best<0)break;
    c=best;cd=bv;cx=c%n;cz=(c-cx)/n;steps++;pts.push({x:o+(cx+.5)*s,z:o+(cz+.5)*s});
  }
  if(!pts.length)return null;
  for(var j=pts.length-1;j>=0;j--){if(j===0||pnLos(ex,ez,pts[j].x,pts[j].z)){res=pts[j];break;}}
  return res||pts[0];
}
var RF={d:null,pc:null,pn:null,hd:new Int32Array(64),tx:1e9,tz:1e9,t:99,ok:false};
function rfRun(tx,tz){
  var n=NV.n,s=NV.s,o=NV.o,B=NV.b,N=n*n,hd=RF.hd,dx,dz;
  if(!RF.d){RF.d=new Uint16Array(N);RF.pc=new Int32Array(N*3);RF.pn=new Int32Array(N*3);
    if(!NV.rd){NV.rd=new Uint8Array(N);for(var rz=0;rz<n;rz++)for(var rx=0;rx<n;rx++)NV.rd[rz*n+rx]=roadAt(o+(rx+.5)*s,o+(rz+.5)*s)?1:0;}}
  var D=RF.d,PC=RF.pc,PX=RF.pn,RD=NV.rd;D.fill(65535);hd.fill(-1);
  var sx=Math.floor((tx-o)/s),sz=Math.floor((tz-o)/s),si=-1,r;
  if(sx<0||sz<0||sx>=n||sz>=n)return false;
  for(r=0;r<12&&si<0;r++)for(dz=-r;dz<=r&&si<0;dz++)for(dx=-r;dx<=r;dx++){if(Math.max(Math.abs(dx),Math.abs(dz))!==r)continue;var a=sx+dx,b=sz+dz;if(a<0||b<0||a>=n||b>=n)continue;if(!B[b*n+a]){si=b*n+a;break;}}
  if(si<0)return false;
  var pool=0,cap=PC.length;
  function push(c,d){var k=d&63;if(pool>=cap)return;PC[pool]=c;PX[pool]=hd[k];hd[k]=pool++;}
  D[si]=0;push(si,0);
  var d=0,left=1,e,c,cx,cz,k,nd,ni,a2,b2,cs;
  while(left>0&&d<60000){
    k=d&63;
    while(hd[k]>=0){
      e=hd[k];hd[k]=PX[e];left--;c=PC[e];if(D[c]!==d)continue;
      cx=c%n;cz=(c-cx)/n;
      for(dz=-1;dz<=1;dz++){b2=cz+dz;if(b2<0||b2>=n)continue;
        for(dx=-1;dx<=1;dx++){if(!dx&&!dz)continue;a2=cx+dx;if(a2<0||a2>=n)continue;ni=b2*n+a2;if(B[ni])continue;
          if(dx&&dz&&(B[cz*n+a2]||B[b2*n+cx]))continue;
          cs=RD[ni]?10:35;if(dx&&dz)cs=Math.round(cs*1.4);nd=d+cs;if(nd<D[ni]){D[ni]=nd;push(ni,nd);left++;}}}
    }
    d++;
  }
  RF.tx=tx;RF.tz=tz;RF.t=0;RF.ok=true;return true;
}
function navPath(x0,z0,x1,z1){
  if(NV.b){
    var far=Math.hypot(x1-RF.tx,z1-RF.tz)>6;
    if(!RF.ok||far||RF.t>1.5){if(!RF.ok||far||RF.t>.4)rfRun(x1,z1);}
    if(RF.ok&&Math.hypot(x1-RF.tx,z1-RF.tz)<=6){
      var n=NV.n,s=NV.s,o=NV.o,B=NV.b,D=RF.d,cx=Math.floor((x0-o)/s),cz=Math.floor((z0-o)/s);
      if(cx>=0&&cz>=0&&cx<n&&cz<n){
        var c=cz*n+cx,cd=D[c];
        if(cd===65535||B[c]){var bd=65535,bc=-1;for(var q=-2;q<=2;q++)for(var w=-2;w<=2;w++){var a=cx+w,b=cz+q;if(a<0||b<0||a>=n||b>=n)continue;var ci=b*n+a;if(D[ci]<bd){bd=D[ci];bc=ci;}}if(bc>=0&&bd<65535){c=bc;cd=bd;cx=c%n;cz=(c-cx)/n;}else cd=65535;}
        if(cd<65535){
          var pts=[{x:x0,z:z0}],st=0;
          while(cd>0&&st<420){
            var best=-1,bv=cd;
            for(var dz=-1;dz<=1;dz++){var b2=cz+dz;if(b2<0||b2>=n)continue;for(var dx=-1;dx<=1;dx++){if(!dx&&!dz)continue;var a2=cx+dx;if(a2<0||a2>=n)continue;var ni=b2*n+a2;if(B[ni]||D[ni]>=bv)continue;if(dx&&dz&&(B[cz*n+a2]||B[b2*n+cx]))continue;bv=D[ni];best=ni;}}
            if(best<0)break;c=best;cd=bv;cx=c%n;cz=(c-cx)/n;st++;pts.push({x:o+(cx+.5)*s,z:o+(cz+.5)*s});
          }
          if(pts.length>1){
            if(!navBl(x1,z1))pts[pts.length-1]={x:x1,z:z1};
            var res=[pts[0]],i0=0;
            while(i0<pts.length-1){var j=pts.length-1;while(j>i0+1&&!navRoadLos(pts[i0].x,pts[i0].z,pts[j].x,pts[j].z))j--;res.push(pts[j]);i0=j;}
            return res;
          }
        }
      }
    }
  }
  return navPathA(x0,z0,x1,z1);
}

// há parede/obstáculo sólido entre dois pontos? (zumbi não bate através de parede)
function wallBtw(ax,az,bx,bz){
  var d=Math.hypot(bx-ax,bz-az),n=Math.max(2,Math.ceil(d/.3)),s,c;
  for(s=1;s<n;s++){var u=s/n,x=ax+(bx-ax)*u,z=az+(bz-az)*u,L=gl(x,z);for(c=0;c<L.length;c++){var k=L[c];if(!k.hi&&dk(k,x,z)<.08)return true;}}
  return false;
}
// o ponto está livre para um carro (folga até casas/árvores/pedras + outros carros)?
function carClear(c,px,pz){
  if(!PN.b)return true;
  if(pnClr(px,pz)<(c.hw||1)+.55)return false;
  for(var j=0;j<cars.length;j++){var o=cars[j];if(o!==c&&Math.hypot(o.x-px,o.z-pz)<2.9)return false;}
  return true;
}
function inBldg(x,z){
  var i,h;
  for(i=0;i<HS.length;i++){h=HS[i];if(Math.abs(x-h[0])<h[2]/2&&Math.abs(z-h[1])<h[3]/2)return true;}
  for(i=0;i<SHOPS.length;i++){h=SHOPS[i];if(Math.abs(x-h.x)<h.w/2&&Math.abs(z-h.z)<h.h/2)return true;}
  return false;
}
function carsBlocked(px,pz,r,self){
  for(var j=0;j<cars.length;j++){var o=cars[j];if(o!==self&&Math.hypot(o.x-px,o.z-pz)<2.4)return true;}
  return false;
}
// ---------- polícia: sai da delegacia a cada POL_KILLS mortes ----------
function polOpen(c){return c.pi>=0&&c.pi<Math.floor(kills/POL_KILLS);}
function polDispatch(){
  var list=[],i,c;
  for(i=0;i<cars.length;i++){c=cars[i];if(c.pol&&!c.dead&&c!==myCar&&c.st==='parked')list.push(c);}
  if(!list.length)return;
  list.sort(function(a,b){return a.pi-b.pi;});
  c=list[0];
  var tries=0;
  while(c.crew.length<2&&botsOn&&tries++<12){
    var aa=Math.random()*6.283,rr=4+Math.random()*5,x=c.x+Math.sin(aa)*rr,z=c.z+Math.cos(aa)*rr;
    if(free(x,z,1.5)){mkEnemy(x,z);var ne=enemies[enemies.length-1];ne.pc=c;c.crew.push(ne);}
  }
  var cand=c.crew.filter(function(e){return !e.dead&&!e.pcm;});
  if(!cand.length)return;
  c.st='board';c.bt=0;c.want=[];c.seat=[null,null];c.tx=P.x;c.tz=P.z;c.pth=null;
  cand.slice(0,2).forEach(function(e,n){e.pcm='walk';e.seatI=n;e.pcT=0;e.pf=0;e.pc=c;c.want.push(e);});
  toast('🚨 A polícia saiu da delegacia!');
}

// ---------- sons ----------
function sndThud(c){
  if(!AC)return;try{
    var d=Math.hypot(c.x-P.x,c.z-P.z);if(d>40)return;
    var o=AC.createOscillator(),g=AC.createGain(),T=AC.currentTime;
    o.type='triangle';o.frequency.setValueAtTime(130,T);o.frequency.exponentialRampToValueAtTime(40,T+.12);
    g.gain.setValueAtTime(.35*(1-d/40),T);g.gain.exponentialRampToValueAtTime(.001,T+.14);
    o.connect(g);g.connect(AC.destination);o.start(T);o.stop(T+.15);
  }catch(e){}
}
function sndAudio(){
  if(!AC)return;
  try{
    if(!engS){var o=AC.createOscillator(),g=AC.createGain();o.type='sawtooth';o.frequency.value=40;g.gain.value=0;o.connect(g);g.connect(AC.destination);o.start();engS={o:o,g:g};}
    if(!sirS){var o2=AC.createOscillator(),g2=AC.createGain();o2.type='square';o2.frequency.value=700;g2.gain.value=0;o2.connect(g2);g2.connect(AC.destination);o2.start();sirS={o:o2,g:g2};}
    var drv=vm==='drive'&&!P.dead,sp=drv?Math.abs(myCar.v):0;
    engS.g.gain.value+=((drv?.035+Math.min(1,sp/25)*.03:0)-engS.g.gain.value)*.15;
    engS.o.frequency.value=38+sp*4.2;
    var best=0;
    for(var i=0;i<cars.length;i++){var c=cars[i];if(c.pol&&c.fl){var d=Math.hypot(c.x-P.x,c.z-P.z);best=Math.max(best,1-d/110);}}
    sirS.g.gain.value+=((best>0?best*.03:0)-sirS.g.gain.value)*.12;
    sirS.o.frequency.value=720+260*Math.sin(sirT*5.5);
  }catch(e){}
}
// ---------- tripulação inimiga: entrar / sair da viatura ----------
function seatLocal(c,i){var s=c.D.seat;return {x:i===0?s[0]:-s[0],y:s[1]-.49+(i===1?.05:0),z:s[2]-.04};}
function crewPath(c,i,u,o){
  var sg=i===0?-1:1,s=c.D.seat,sl=seatLocal(c,i),bx=sg*(c.hw-.05),ax=sg*(c.hw+.95);
  if(u<.5){var q=u/.5;o.x=lerp(ax,bx,q);o.y=lerp(0,.1,q);o.z=s[2];}
  else{var q2=(u-.5)/.5;o.x=lerp(bx,sl.x,q2);o.y=lerp(.1,sl.y,q2);o.z=lerp(s[2],sl.z,q2);}
}
function crewPose(e,k){
  if(e.cj){e.g.scale.setScalar(1-.12*k);cjE(e,e.dtL||.016,{raw:1,seat:k,seatAnim:e.seatI===1?'Sitting_Idle':'Driving'});return;}
  var a=e.an;
  a.hL.rotation.x=a.hR.rotation.x=1.5*k;a.kL.rotation.x=a.kR.rotation.x=-1.5*k;
  a.body.position.y=-.2*k;a.up.rotation.x=-.06*k;
  a.sL.rotation.set(lerp(1,1.35,k),0,lerp(.7,.25,k));a.sR.rotation.set(lerp(.75,1.35,k),0,lerp(-.35,-.25,k));
  a.eL.rotation.x=lerp(.6,.5,k);a.eR.rotation.x=lerp(.9,.5,k);
  e.g.scale.setScalar(1-.26*k);e.parts.gn.visible=k<.55;
}
function leaveCar(e){
  var c=e.pc;e.pcm=null;
  if(c)for(var i=0;i<2;i++)if(c.seat[i]===e)c.seat[i]=null;
  crewPose(e,0);e.g.rotation.set(0,e.yaw,0);
}
function segRect(ax,az,bx,bz,hx,hz){
  var dx=bx-ax,dz=bz-az,t0=0,t1=1,p=[-dx,dx,-dz,dz],q=[ax+hx,hx-ax,az+hz,hz-az],i,r;
  for(i=0;i<4;i++){
    if(p[i]===0){if(q[i]<0)return false;}
    else{r=q[i]/p[i];if(p[i]<0){if(r>t1)return false;if(r>t0)t0=r;}else{if(r<t0)return false;if(r<t1)t1=r;}}
  }
  return true;
}
function planAround(c,x,z,tx,tz,o){
  var s=Math.sin(c.yaw),co=Math.cos(c.yaw);
  var ax=(x-c.x)*co-(z-c.z)*s,az=(x-c.x)*s+(z-c.z)*co-c.zc,bx=(tx-c.x)*co-(tz-c.z)*s,bz=(tx-c.x)*s+(tz-c.z)*co-c.zc;
  var hx=c.hw+.45,hz=c.hl+.45;
  if(!segRect(ax,az,bx,bz,hx,hz)){o.x=tx;o.z=tz;return;}
  var cs=[[hx*1.01,hz*1.01],[hx*1.01,-hz*1.01],[-hx*1.01,hz*1.01],[-hx*1.01,-hz*1.01]],best=1e9,bi=-1,near=1e9,ni=0,i,j;
  var clear=function(x0,z0,x1,z1){return !segRect(x0,z0,x1,z1,hx-.03,hz-.03);};
  for(i=0;i<4;i++){
    var cx=cs[i][0],cz=cs[i][1],dn=Math.hypot(cx-ax,cz-az);
    if(dn<near){near=dn;ni=i;}
    if(!clear(ax,az,cx,cz))continue;
    var sc=1e9;
    if(clear(cx,cz,bx,bz))sc=dn+Math.hypot(bx-cx,bz-cz);
    else for(j=0;j<4;j++){if(j===i)continue;var jx=cs[j][0],jz=cs[j][1];if(clear(cx,cz,jx,jz)&&clear(jx,jz,bx,bz)){var s2=dn+Math.hypot(jx-cx,jz-cz)+Math.hypot(bx-jx,bz-jz);if(s2<sc)sc=s2;}}
    if(sc<best){best=sc;bi=i;}
  }
  if(bi<0)bi=ni;
  var lx=cs[bi][0],lz=cs[bi][1]+c.zc;
  o.x=c.x+lx*co+lz*s;o.z=c.z-lx*s+lz*co;
}
function crewMove(e,tx,tz,sp,dt,c){
  var o=ctmp2,i;
  var wq=navWp(e,tx,tz,dt);if(c)planAround(c,e.x,e.z,wq.x,wq.z,o);else{o.x=wq.x;o.z=wq.z;}
  var dx=o.x-e.x,dz=o.z-e.z,d=Math.hypot(dx,dz);
  if(d>.05){var want=Math.atan2(-dx,-dz);e.yaw+=Math.max(-10*dt,Math.min(10*dt,adiff(e.yaw,want)));var st=Math.min(sp*dt,d);e.x+=dx/d*st;e.z+=dz/d*st;}
  for(i=0;i<colliders.length;i++){var k=colliders[i];if(!k.hi&&Math.abs(k.x-e.x)<k.r+.7&&Math.abs(k.z-e.z)<k.r+.7)pushK(k,e,.5);}
  for(i=0;i<cars.length;i++)carPush(cars[i],e,.5);
  SF.clamp(e);
  e.vx=-Math.sin(e.yaw)*sp;e.vz=-Math.cos(e.yaw)*sp;
  e.g.position.set(e.x,gh(e.x,e.z),e.z);e.g.rotation.set(0,e.yaw,0);animE(e,dt,sp);
}
function crewPlace(e,c,i,u,k,yFrom,yTo){
  crewPath(c,i,u,cvp);carWorld(c,cvp.x,cvp.z,ctmp);
  e.x=ctmp.x;e.z=ctmp.z;e.g.position.set(ctmp.x,c.y+cvp.y,ctmp.z);
  e.yaw=lerpA(yFrom,yTo,ease(u*1.3));e.g.rotation.set(0,e.yaw,0);crewPose(e,k);
}
function crewSeat(e,c,i){
  var sl=seatLocal(c,i);carWorld(c,sl.x,sl.z,ctmp);
  e.x=ctmp.x;e.z=ctmp.z;e.g.position.set(ctmp.x,c.y+sl.y,ctmp.z);e.yaw=c.yaw;e.g.rotation.set(c.pitch,c.yaw,c.roll,'YXZ');
  e.vx=-Math.sin(c.yaw)*c.v;e.vz=-Math.cos(c.yaw)*c.v;crewPose(e,1);
}
function carCrew(e,dt){
  var c=e.pc,m=e.pcm,i=e.seatI,sd=i===0?'L':'R',dr=c.doors[sd],sg=i===0?-1:1,sz=c.D.seat[2];
  e.pcT+=dt;
  if(m==='walk'){
    if(c.st!=='board'||e.pcT>14){e.pcm=null;return;}
    carWorld(c,sg*(c.hw+.95),sz,ctmp);var tx=ctmp.x,tz=ctmp.z;
    if(Math.hypot(tx-e.x,tz-e.z)<.5){e.pcm='enter';e.pcT=0;e.pf=0;dr.goal=DOPEN;e.yaw=c.yaw+sg*Math.PI/2;e.g.rotation.set(0,e.yaw,0);e.vx=e.vz=0;animE(e,dt,0);return;}
    crewMove(e,tx,tz,4.6,dt,c);return;
  }
  if(m==='enter'){
    e.cone.visible=false;
    var u=Math.max(0,Math.min(1,(e.pcT-.35)/.9));
    crewPlace(e,c,i,u,ease((u-.25)/.75),c.yaw+sg*Math.PI/2,c.yaw);
    if(e.pcT>=1.3){e.pcm='seat';e.pcT=0;c.seat[i]=e;closeLater(c,sd,.15);}
    return;
  }
  if(m==='seat'){e.cone.visible=false;crewSeat(e,c,i);seatFire(e,c,dt);return;}
  if(m==='xopen'){
    if(!e.pf){e.pf=1;dr.goal=DOPEN;}
    crewSeat(e,c,i);
    if(e.pcT>.45){e.pcm='exit';e.pcT=0;e.pf=0;}
    return;
  }
  if(m==='exit'){
    var u2=Math.min(1,e.pcT/.9);
    crewPlace(e,c,i,1-ease(u2),1-ease(u2/.75),c.yaw,c.yaw-sg*Math.PI/2);
    if(u2>=1){
      e.pcm=null;c.seat[i]=null;crewPose(e,0);e.cone.visible=true;closeLater(c,sd,.45);
      e.yaw=Math.atan2(-(P.x-e.x),-(P.z-e.z));
      e.state='chase';e.mode='';e.lost=0;e.lx=P.x;e.lz=P.z;e.cool=.7+Math.random()*.5;e.alert=false;
      e.g.position.set(e.x,gh(e.x,e.z),e.z);e.g.rotation.set(0,e.yaw,0);
    }
  }
}
function seatFire(e,c,dt){
  var W=wt(e);
  e.cool-=dt;if(e.rl>0){e.rl-=dt;if(e.rl<=0){e.rl=0;e.ammo=W.mag;e.bs=1;}}
  if(e.rt>0)e.rt-=dt;if(e.stg>0)e.stg-=dt;
  if(e.sfT>0){e.sfT-=dt;if(!e.cj)e.parts.gn.visible=true;}
  var dr=c.seat[0]&&!c.seat[0].dead?c.seat[0]:null;
  if(e.seatI!==1||!dr||(c.st!=='drive'&&c.st!=='stop')||P.dead||c.dead){e.aim=Math.max(0,(e.aim||0)-dt);return;}
  var d=Math.hypot(P.x-e.x,P.z-e.z),ty=vm==='foot'?P.gy+1.2:P.gy+1.0;
  if(d>48||d<2||!los(e.x,e.z,P.x,P.z,c.y+1.1,ty)){e.aim=Math.max(0,(e.aim||0)-dt*.5);return;}
  e.aim=(e.aim||0)+dt;
  if(e.aim<.6||e.cool>0)return;
  if(eFire(e,true,undefined,undefined,undefined,1.25)){if(!e.cj)e.parts.gn.visible=true;e.sfT=.25;}
}
// ---------- IA da viatura ----------
function aliveSeat(c){var n=0;for(var i=0;i<2;i++)if(c.seat[i]&&!c.seat[i].dead)n++;return n;}
function needCrew(){
  for(var i=0;i<cars.length;i++){var c=cars[i];if(c.pol&&!c.dead&&c!==myCar&&c.st==='parked'&&c.crew.length<2&&Math.hypot(c.x-P.x,c.z-P.z)>30)return c;}
  return null;
}
function heardShot(){
  for(var i=0;i<cars.length;i++){
    var c=cars[i];if(!c.pol||c.dead||c===myCar||!polOpen(c))continue;
    var d=Math.hypot(c.x-P.x,c.z-P.z);
    if(c.st==='parked'){
      if(d<28||d>140)continue;
      var cand=[];
      for(var k=0;k<c.crew.length;k++){var e=c.crew[k];if(!e.dead&&!e.pcm&&e.state==='patrol'&&Math.hypot(e.x-c.x,e.z-c.z)<42)cand.push(e);}
      if(!cand.length)continue;
      cand.sort(function(a,b){return Math.hypot(a.x-c.x,a.z-c.z)-Math.hypot(b.x-c.x,b.z-c.z);});
      c.st='board';c.bt=0;c.want=[];c.seat=[null,null];c.tx=P.x;c.tz=P.z;
      cand.slice(0,2).forEach(function(e,n){e.pcm='walk';e.seatI=n;e.pcT=0;e.pf=0;e.pc=c;c.want.push(e);});
    }else if(c.st==='board'||c.st==='drive'){c.tx=P.x;c.tz=P.z;}
  }
}
function polAI(c,dt){
  var th=0,st=0,hb2=1,i,e;
  c.crew=c.crew.filter(function(q){return !q.dead;});
  c.fl=((c.st==='drive'||c.st==='stop')&&!c.dead)?1:0;
  if(c.st==='board'){
    c.bt+=dt;var bo=0;
    for(i=0;i<c.want.length;i++){e=c.want[i];if(!e.dead&&(e.pcm==='walk'||e.pcm==='enter'))bo++;}
    if(c.bt>16){for(i=0;i<c.want.length;i++){e=c.want[i];if(e.pcm==='walk')e.pcm=null;}bo=0;}
    if(bo===0){if(aliveSeat(c)>0){c.st='drive';c.stk=0;c.rev=0;c.pth=null;toast('🚨 Viatura a caminho!');}else c.st='parked';}
  }else if(c.st==='drive'){
    var drv=(c.seat[0]&&!c.seat[0].dead)?c.seat[0]:((c.seat[1]&&!c.seat[1].dead)?c.seat[1]:null);
    if(!drv)c.st='parked';
    else{
      var d=Math.hypot(c.x-P.x,c.z-P.z),see=false,pcar=(myCar&&vm!=='foot')?myCar:null,mvg=!!pcar&&Math.abs(pcar.v)>3.5,inC=!!pcar&&vm==='drive';
      if(!P.dead&&d<55)see=los(c.x,c.z,P.x,P.z,c.y+1.3,P.gy+1.2);
      if(see||(mvg&&d<90)||(inC&&d<130)){c.tx=P.x;c.tz=P.z;}   // em perseguição de carro a polícia sempre sabe onde você está
      var dd=Math.hypot(c.tx-c.x,c.tz-c.z);
      if(P.dead||c.burn||(!inC&&!mvg&&(d<13||(see&&d<19)||dd<6))||(inC&&d<5&&Math.abs(pcar.v)<1.5))c.st='stop';
      else{
        // rota A* pelo mapa (evita casas, árvores, muros) + seguimento de pontos
        c.pthT-=dt;
        if(!c.pth||c.pthT<=0||Math.hypot(c.tx-c.pthX,c.tz-c.pthZ)>7){c.pth=navPath(c.x,c.z,c.tx,c.tz);c.pti=1;c.pthT=1.2;c.pthX=c.tx;c.pthZ=c.tz;}
        var ax=c.tx,az=c.tz,pt=c.pth;
        if(pt&&pt.length>1){
          while(c.pti<pt.length-1&&Math.hypot(pt[c.pti].x-c.x,pt[c.pti].z-c.z)<4.5)c.pti++;
          var bi=c.pti;
          for(var q=Math.min(pt.length-1,c.pti+3);q>c.pti;q--){if(Math.hypot(pt[q].x-c.x,pt[q].z-c.z)<28&&navRoadLos(c.x,c.z,pt[q].x,pt[q].z)){bi=q;break;}}
          ax=pt[bi].x;az=pt[bi].z;
        }
        var dx=ax-c.x,dz=az-c.z,df=adiff(c.yaw,Math.atan2(-dx,-dz)),fx=-Math.sin(c.yaw),fz=-Math.cos(c.yaw);
        // percepção: distância livre à frente (casas, árvores, pedras, muros, outros carros) em 5 direções
        var look=Math.max(10,Math.min(30,Math.abs(c.v)*1.3+7));
        var od=function(a){var ca=Math.cos(a),sa=Math.sin(a),ox=fx*ca+fz*sa,oz=fz*ca-fx*sa;for(var L=2.5;L<=look;L+=1.5){if(!carClear(c,c.x+ox*L,c.z+oz*L))return L-1.5;}return look+1;};
        var dC=od(0),dL=od(.4),dR=od(-.4),dL2=od(.85),dR2=od(-.85),sl=Math.max(-1,Math.min(1,df*1.8));
        var lf=Math.max(dL,dL2*.8),rt=Math.max(dR,dR2*.8),nr=Math.min(dC,dL,dR);
        if(nr<look*.9){   // algo no caminho: vira para o lado mais livre, tanto mais forte quanto mais perto
          var away=lf>=rt?1:-1,need=Math.max(.45,Math.min(1,1.2-nr/look));
          if(dC<look*.9)sl=away*need;
          else if(dL<look*.6)sl=Math.min(sl,-need*.8);
          else sl=Math.max(sl,need*.8);
        }
        var tv=inC?(dd>40?25:(dd>16?22:(dd>8?Math.max(9,Math.abs(pcar.v)+5):Math.max(0,Math.abs(pcar.v)-.5)))):(mvg?(dd>40?25:(dd>16?21:Math.max(13,pcar.v+4))):(dd>45?19:(dd>26?15:11)));
        if(Math.abs(df)>.9)tv=Math.min(tv,8);if(Math.abs(df)>1.5)tv=Math.min(tv,5.5);
        // frenagem antecipada: v² = 2·a·(distância livre) — freia ANTES de chegar no obstáculo para poder virar
        if(dC<=look)tv=Math.min(tv,Math.sqrt(2*7*Math.max(0,dC-5))+2.5);
        // curva fechada logo à frente na rota: reduz antes de virar
        if(pt&&pt.length>2){var a1=pt[Math.min(pt.length-1,c.pti)],a2=pt[Math.min(pt.length-1,c.pti+1)],ds=Math.hypot(a1.x-c.x,a1.z-c.z),t1=Math.atan2(-(a1.x-c.x),-(a1.z-c.z)),t2=Math.atan2(-(a2.x-a1.x),-(a2.z-a1.z));if(Math.abs(adiff(t1,t2))>.7&&ds<20)tv=Math.min(tv,Math.max(5.5,ds*.8+2.5));}
        th=c.v<tv?1:(c.v>tv+1.5?-1:0);
        if(Math.abs(c.v)<.7&&tv>2)c.stk+=dt;else c.stk=0;
        // encostado/sem saída à frente: dá ré (só se a traseira estiver livre) e tenta de novo
        var rearOK=carClear(c,c.x-fx*4,c.z-fz*4);
        if(c.rev<=0&&((c.stk>1.4)||(dC<3.2&&Math.abs(c.v)<2.2&&c.stk>.35))&&(rearOK||c.stk>2.4)){c.rev=1.3;c.stk=0;c.rdir=lf>=rt?-1:1;c.pthT=0;}
        if(c.rev>0){c.rev-=dt;th=-1;sl=c.rdir;}
        st=-sl;hb2=0;
      }
    }
  }
  if(c.st==='stop'&&Math.abs(c.v)<.6){c.st='exit';for(i=0;i<2;i++){e=c.seat[i];if(e&&!e.dead){e.pcm='xopen';e.pcT=0;e.pf=0;}}}
  if(c.st==='exit'&&aliveSeat(c)===0)c.st='parked';
  c.aiT=th;c.aiS=st;c.aiH=hb2;
}
// ---------- loop dos carros ----------
var polQ=[];
function polRespawn(dt){
  var i,j,c;
  for(i=0;i<cars.length;i++){c=cars[i];if(c.pol&&c.dead&&!c.rsq){c.rsq=1;polQ.push({t:12,pi:c.pi});}}
  for(i=polQ.length-1;i>=0;i--){
    var q=polQ[i];q.t-=dt;if(q.t>0)continue;
    var pcp=SF.pcars[Math.max(0,q.pi)%3],px=pcp[0],pz=pcp[1],ok=Math.hypot(P.x-px,P.z-pz)>4;
    for(j=0;j<cars.length&&ok;j++){var o=cars[j];if(!o.dead&&Math.hypot(o.x-px,o.z-pz)<4)ok=false;}
    if(!ok){q.t=2;continue;}
    polQ.splice(i,1);
    var nc=mkCar('car2',px,pz,0);nc.fl=0;nc.pi=q.pi;updCarTr(nc,1);nc.g.updateMatrixWorld(true);
    for(var n=0,tr=0;botsOn&&n<2&&tr<30;tr++){var aa=Math.random()*6.283,rr=4+Math.random()*4,x=px+Math.sin(aa)*rr,z=pz+Math.cos(aa)*rr;if(free(x,z,1.5)){mkEnemy(x,z);var ne=enemies[enemies.length-1];ne.pc=nc;nc.crew.push(ne);n++;}}
    if(polOpen(nc)&&nc.crew.length){nc.st='board';nc.bt=0;nc.want=[];nc.seat=[null,null];nc.tx=P.x;nc.tz=P.z;nc.pth=null;nc.crew.slice(0,2).forEach(function(e,n2){e.pcm='walk';e.seatI=n2;e.pcT=0;e.pf=0;e.pc=nc;nc.want.push(e);});}
  }
}
function stepCars(dt,t){
  var i,j,c;sirT=t;polRespawn(dt);
  for(i=0;i<cars.length;i++){
    c=cars[i];var th=0,st=0,hb2=1;c.dcd-=dt;
    if(c.dead){}
    else if(c===myCar){if(vm==='drive'&&!P.dead){th=carIn.thr;st=carIn.str;hb2=carIn.hb;}}
    else{polAI(c,dt);th=c.aiT;st=c.aiS;hb2=c.aiH;}
    carPhys(c,dt,th,st,hb2);
    if(c.burn&&!c.dead){c.bt2-=dt;if(c.bt2<=0)boomCar(c);}
    carFx(c,dt);
  }
  for(i=0;i<cars.length;i++)for(j=i+1;j<cars.length;j++)carVsCar(cars[i],cars[j]);
  if(myCar&&vm==='drive'&&!myCar.dead)runOver(myCar);
  for(i=0;i<cars.length;i++){
    c=cars[i];updCarTr(c,dt);c.g.updateMatrixWorld(true);
    for(j=0;j<c.wh.length;j++){var w=c.wh[j];if(w.gone)continue;w.m.rotation.x-=c.v*dt/w.r;if(w.fr)w.s.rotation.y=c.steer;}
    for(var k in c.doors){
      var d=c.doors[k],gl2=d.goal;if(d.gone)continue;
      d.a+=(gl2-d.a)*Math.min(1,dt*6.5);if(Math.abs(gl2-d.a)<.004)d.a=gl2;
      d.g.rotation.y=d.sgn*d.a;
      if(d.was&&d.a===0){d.was=0;sndThud(c);}if(d.a>.3)d.was=1;
    }
    for(j=c.dq.length-1;j>=0;j--){c.dq[j].t-=dt;if(c.dq[j].t<=0){c.doors[c.dq[j].s].goal=0;c.dq.splice(j,1);}}
    if(c.pol&&!c.dead){var ph=Math.floor(t/.2)%2,on=c.fl;c.sir[0].material.color.setHex(on&&!ph?0xff2020:0x550000);c.sir[1].material.color.setHex(on&&ph?0x2a5cff:0x00103a);}
    if(c.pol&&!c.dead&&c!==myCar)polHit(c,dt);
  }
  fxStep(dt);debStep(dt);
  sndAudio();
}
// ---------- jogador: entrar e sair ----------
function setVM(m){
  vm=m;var f=m==='foot';
  gun.visible=f&&!(thr&&!thr.fly);scoped=false;scopeEl.style.display='none';flash.visible=false;fl.intensity=0;
  adsOn=false;crouch=false;sprT=false;rl=0;
  fireEl.textContent=m==='drive'?'FREIO':'FOGO';crossEl.style.display=f?'':'none';
  if(myCar)ensureCJDrv(myCar);
  if(myCar&&myCar.drv)myCar.drv.visible=(m==='drive'&&viewM===0);
  if(f){cam.fov=72;cam.updateProjectionMatrix();}
}
function crateNear(){return !!(dr&&dr.state==='ready'&&!P.dead&&Math.hypot(P.x-dr.x,P.z-dr.z)<=3.4);}
function nearCar(){
  var best=null,bd=3.0;
  for(var i=0;i<cars.length;i++){
    var c=cars[i];
    if(c.dead||c.st==='board'||c.st==='drive'||c.st==='stop'||c.st==='exit'||aliveSeat(c)>0)continue;
    var d=carBoxD(c,P.x,P.z);
    if(d<bd){bd=d;best=c;}
  }
  return best;
}
function carAct(){
  if(P.dead||seq)return;
  if(vm==='foot'){
    if(thr)return;
    var c=nearCar();if(!c)return;
    myCar=c;c.st='player';c.pth=null;
    c.crew.forEach(function(q){q.pc=null;});c.crew=[];
    startEnter(c);
  }else if(vm==='drive'){
    if(Math.abs(myCar.v)>4){toast('Pare o carro para sair 🚗');return;}
    startExit(myCar);
  }
}
function startEnter(c){
  var sd='L',sg=-1;
  carWorld(c,-(c.hw+.9),c.D.seat[2],ctmp);var dl=Math.hypot(ctmp.x-P.x,ctmp.z-P.z);
  carWorld(c,(c.hw+.9),c.D.seat[2],ctmp);var dR=Math.hypot(ctmp.x-P.x,ctmp.z-P.z);
  if(dR<dl-.5){sd='R';sg=1;}
  seq={k:'enter',c:c,t:0,side:sd,sg:sg,x0:cam.position.x,y0:cam.position.y,z0:cam.position.z,yaw0:P.yaw,p0:P.pitch,f1:0,f2:0,f3:0};
  setVM('enter');
}
function startExit(c){
  var sg=-1,sd='L';carWorld(c,-(c.hw+.9),c.D.seat[2],ctmp);
  if(ptBlocked(ctmp.x,ctmp.z,.5)){carWorld(c,(c.hw+.9),c.D.seat[2],ctmp2);if(!ptBlocked(ctmp2.x,ctmp2.z,.5)){sg=1;sd='R';}}
  seq={k:'exit',c:c,t:0,side:sd,sg:sg,p0:{x:cam.position.x,y:cam.position.y,z:cam.position.z,yaw:P.yaw,pitch:P.pitch},f1:0};
  setVM('exit');
}
function toggleView(){
  if(vm!=='drive'||seq)return;
  camB={x:cam.position.x,y:cam.position.y,z:cam.position.z,yaw:P.yaw,pitch:P.pitch,t:0,dur:.5};
  viewM^=1;orbY=orbP=0;if(myCar.drv)myCar.drv.visible=(viewM===0);
  toast(viewM?'Vista interna':'Vista externa');
}
function eyeAt(c,lx,ly,lz,o){carWorld(c,lx,lz,ctmp);o.x=ctmp.x;o.z=ctmp.z;o.y=c.y+ly;}
function setPose(o){cam.position.set(o.x,o.y,o.z);cam.rotation.set(o.pitch,o.yaw,0,'YXZ');P.yaw=o.yaw;P.pitch=o.pitch;}
function chasePose(c,o,dt){
  camYawS+=adiff(camYawS,c.yaw+orbY)*Math.min(1,dt*3.5);
  var D=6.3,H=2.5+orbP*3;
  o.x=c.x+Math.sin(camYawS)*D;o.z=c.z+Math.cos(camYawS)*D;o.y=c.y+H;
  var gy=gh(o.x,o.z)+.8;if(o.y<gy)o.y=gy;
  var dx=c.x-o.x,dy=c.y+1.1-o.y,dz=c.z-o.z;o.yaw=Math.atan2(-dx,-dz);o.pitch=Math.atan2(dy,Math.hypot(dx,dz));
}
function cockPose(c,o){
  var s=c.D.seat;eyeAt(c,s[0]+.03,s[1]+.62,s[2]-.05,o);
  o.yaw=c.yaw+Math.max(-2.2,Math.min(2.2,orbY));o.pitch=Math.max(-.9,Math.min(.9,-orbP*.9))+c.pitch*.6;
}
function bez(c,a,b,d,u,o){var m=1-u;eyeAt(c,m*m*a[0]+2*m*u*b[0]+u*u*d[0],m*m*a[1]+2*m*u*b[1]+u*u*d[1],m*m*a[2]+2*m*u*b[2]+u*u*d[2],o);}
function seqStep(dt){
  var s=seq,c=s.c,D=c.D,o=cvPose,t=(s.t+=dt),sg=s.sg,dor=c.doors[s.side],sz=D.seat[2],sx=D.seat[0],sy=D.seat[1];
  var spot=sg*(c.hw+.9),seatEye=[sx+.03,sy+.62,sz-.05],door=[sg*(c.hw-.1),1.45,sz-.05],out=[spot,1.7,sz];
  if(s.k==='enter'){
    var yf=c.yaw+sg*Math.PI/2;
    if(t<.8){var u=ease(t/.8);carWorld(c,spot,sz,ctmp);o.x=lerp(s.x0,ctmp.x,u);o.z=lerp(s.z0,ctmp.z,u);o.y=lerp(s.y0,c.y+1.7,u);o.yaw=lerpA(s.yaw0,yf,u);o.pitch=lerp(s.p0,-.2,u);}
    else if(t<1.5){eyeAt(c,out[0],out[1],out[2],o);o.yaw=yf;o.pitch=-.2;if(!s.f1){s.f1=1;dor.goal=DOPEN;}}
    else if(t<2.6){var u2=ease((t-1.5)/1.1);bez(c,out,door,seatEye,u2,o);o.yaw=lerpA(yf,c.yaw,u2);o.pitch=lerp(-.2,0,u2);}
    else if(t<3.15){eyeAt(c,seatEye[0],seatEye[1],seatEye[2],o);o.yaw=c.yaw;o.pitch=0;if(!s.f3){s.f3=1;dor.goal=0;}}
    else{
      camB={x:o.x,y:o.y,z:o.z,yaw:o.yaw,pitch:o.pitch,t:0,dur:.7};camYawS=c.yaw;orbY=orbP=0;orbT=0;seq=null;setVM('drive');
      return;
    }
  }else{
    var yo=c.yaw-sg*Math.PI/2;
    if(t<.5){var u3=ease(t/.5);eyeAt(c,seatEye[0],seatEye[1],seatEye[2],ctmp2.o=ctmp2.o||{x:0,y:0,z:0});var q=ctmp2.o;o.x=lerp(s.p0.x,q.x,u3);o.y=lerp(s.p0.y,q.y,u3);o.z=lerp(s.p0.z,q.z,u3);o.yaw=lerpA(s.p0.yaw,c.yaw,u3);o.pitch=lerp(s.p0.pitch,0,u3);}
    else if(t<1.1){eyeAt(c,seatEye[0],seatEye[1],seatEye[2],o);o.yaw=lerpA(c.yaw,yo,ease((t-.5)/.6));o.pitch=0;if(!s.f1&&t>.55){s.f1=1;dor.goal=DOPEN;}}
    else if(t<2.2){var u4=ease((t-1.1)/1.1);bez(c,seatEye,door,out,u4,o);o.yaw=yo;o.pitch=lerp(0,-.12,u4);}
    else{
      carWorld(c,spot,sz,ctmp);P.x=ctmp.x;P.z=ctmp.z;P.gy=gh(P.x,P.z);P.yaw=yo;P.pitch=-.12;
      closeLater(c,s.side,.5);c.st='parked';seq=null;setVM('foot');
      cam.position.set(P.x,P.gy+1.7,P.z);cam.rotation.set(P.pitch,P.yaw,0,'YXZ');
      return;
    }
  }
  P.x=o.x;P.z=o.z;setPose(o);
}
function stepVeh(dt){
  var c=myCar,o=cvPose;
  if(c&&c.cjd&&c.drv&&c.drv.visible&&!c.cjErr){try{c.cjd.upd(dt,{raw:1,seat:1,seatAnim:'Driving'});}catch(er){c.cjErr=1;console.error('CJ drv',er);}}
  if(vm==='drive'){
    P.x=c.x;P.z=c.z;P.gy=c.y;
    if(lT===null){orbT+=dt;if(orbT>1.8){var f=Math.exp(-dt*1.6);orbY*=f;orbP*=f;}}
    if(viewM===0)chasePose(c,o,dt);else cockPose(c,o);
    if(camB){
      camB.t+=dt;var u=ease(camB.t/camB.dur);
      o.x=lerp(camB.x,o.x,u);o.y=lerp(camB.y,o.y,u);o.z=lerp(camB.z,o.z,u);o.yaw=lerpA(camB.yaw,o.yaw,u);o.pitch=lerp(camB.pitch,o.pitch,u);
      if(camB.t>=camB.dur)camB=null;
    }
    setPose(o);
    var tf=72+Math.min(14,Math.abs(c.v)*.45);if(Math.abs(tf-cam.fov)>.05){cam.fov+=(tf-cam.fov)*Math.min(1,dt*4);cam.updateProjectionMatrix();}
    var st='🚗 '+Math.round(Math.abs(c.v)*3.6)+' km/h  ·  V: vista';if(st!==lastA){lastA=st;ammoEl.textContent=st;}
  }else if(seq)seqStep(dt);
  cam.updateMatrixWorld(true);
}
function updCarUI(){
  var s='',show=false;
  if(vm==='foot'&&!P.dead&&!(thr&&!thr.fly)&&nearCar()){show=true;s='🚗 ENTRAR';}
  else if(vm==='drive'&&!P.dead){show=true;s='🚪 SAIR';}
  if(s&&s!==cbT){cbT=s;carBtn.textContent=s;}
  carBtn.style.display=show?'block':'none';
}
// ---------- posicionamento inicial ----------
function carSpot(cx,cz,r0,r1,minPd){
  for(var r=r0;r<=r1;r+=2.5)for(var a=.6;a<6.9;a+=.45){var x=cx+Math.sin(a)*r,z=cz+Math.cos(a)*r;if(free(x,z,3.4)&&(!minPd||Math.hypot(x-P.x,z-P.z)>minPd))return {x:x,z:z,a:a};}
  return null;
}
(function(){
  var s=carSpot(SF.sp.x,SF.sp.z,5,26,0);if(!s)s={x:SF.sp.x+4,z:SF.sp.z,a:1};
  myCar=mkCar('car1',s.x,s.z,s.a+Math.PI/2);

  for(var n=0;n<3;n++){var pc=mkCar('car2',SF.pcars[n][0],SF.pcars[n][1],0);pc.fl=0;pc.pi=n;}
  for(var n3=0;n3<12;n3++){var p3=null;for(var t3=0;t3<300&&!p3;t3++){var q3=SF.road1(3.6),ok3=!!q3&&!inSta(q3.x,q3.z);for(var r3=0;r3<cars.length&&ok3;r3++)if(Math.hypot(cars[r3].x-q3.x,cars[r3].z-q3.z)<28)ok3=false;if(ok3)p3=q3;}if(p3)mkCar('car1',p3.x,p3.z,Math.random()*6.28);}SF.det=false;
  for(var i=0;i<cars.length;i++){updCarTr(cars[i],1);cars[i].g.updateMatrixWorld(true);}
})();
navBuild();pnBuild();
if(window.__M3D_TEST)window.__M3D={P:P,cars:cars,enemies:enemies,cam:cam,get vm(){return vm;},get seq(){return seq;},carAct:carAct,heardShot:heardShot,toggleView:toggleView,carIn:carIn,keys:keys,get myCar(){return myCar;},scene:scene,hitEnemy:hitEnemy,inCar:inCar,carShot:carShot,get viewM(){return viewM;}};

for(var ni=0;ni<NEN;ni++)spawn(28);
hudHp();

// === INVENTÁRIO ===
var invEl=document.getElementById('inv');
function renderInv(){
  var h='';
  for(var i=0;i<inv.length;i++){h+='<div class="slot'+(inv[i]===cw?' on':'')+'" data-act="slot" data-i="'+i+'">'+WP[inv[i]].s+'<b>'+(i+1)+'</b></div>';}
  invEl.innerHTML=h;
}
function equip(i){
  var k=inv[i];if(!k)return;
  cw=k;rl=0;
  for(var q in gm)gm[q].visible=(q===k);
  var W=WP[k];MUZ.set(0,.012,W.mz);flash.position.z=W.mz-.03;
  cool=Math.max(cool,.15);flashT=0;flash.visible=false;
  renderInv();
}
function uiAt(x,y){
  var el=document.elementFromPoint(x,y);
  while(el&&el!==document.body){if(el.dataset&&el.dataset.act)return el;el=el.parentNode;}
  return null;
}
function uiAct(el){
  var a=el.dataset.act;
  if(a==='slot')equip(+el.dataset.i);
  else if(a==='open')openCrate();
  else if(a==='tps'){if(MPX.tps)MPX.tps();}else if(a==='fl'){if(MPX.fl)MPX.fl();}else if(a==='buy'){if(MPX.buy)MPX.buy();}else if(a==='gbuy'){if(MPX.gbuy)MPX.gbuy();}else if(a==='wnext')cycleW(1);else if(a==='wprev')cycleW(-1);else if(a==='throw')throwFlare();else if(a==='ads')adsOn=!adsOn;else if(a==='rl')startReload();else if(a==='jump')jumpReq=true;else if(a==='crouch')crouch=!crouch;else if(a==='spr')sprT=!sprT;else if(a==='heal')useKit();else if(a==='punch')doPunch();else if(a==='push')doPush();else if(a==='gfx')cycleQ();else if(a==='car')carAct();else if(a==='view')toggleView();
}
renderInv();


// === TROCA DE ARMA (estilo GTA San Andreas): toque no ícone, roda do mouse, Q / Tab ===
var WORD=['pan','bat','knife','sword','pist','rev','shot','smg','lmg','ak','dmr','snip'];
var cwT=0;
function cycleW(d){
  if(P.dead||inv.length<2)return;
  var nw=Date.now();if(nw-cwT<140)return;cwT=nw;
  var own=inv.slice().sort(function(a,b){return WORD.indexOf(a)-WORD.indexOf(b);});
  var i=own.indexOf(cw);if(i<0)i=0;i=(i+(d||1)+own.length)%own.length;
  if(own[i]===cw)return;
  equip(inv.indexOf(own[i]));
  var wb=document.getElementById('wbox');if(wb){wb.classList.remove('sw');void wb.offsetWidth;wb.classList.add('sw');}
}
addEventListener('wheel',function(e){
  if(inMenu||paused||P.dead)return;
  if(e.target&&e.target.closest&&e.target.closest('#mp,#pause,#set,#shop,#gshop'))return;
  cycleW(e.deltaY>0?1:-1);
},{passive:true});

// === AIRDROP ===
var dropEl=document.getElementById('dinfo'),actEl=document.getElementById('act'),toastEl=document.getElementById('toast'),toastT=0;
var dr=null,nextDrop=50;   // dr = airdrop atual; nextDrop = segundos até o próximo sinalizador
var smokeGeo=new THREE.SphereGeometry(.28,7,6);
var flareL=new THREE.PointLight(0xff4a30,0,14);scene.add(flareL);
var ARR=['⬆','↖','⬅','↙','⬇','↘','➡','↗'];
function toast(s){toastEl.innerHTML=s;toastEl.style.opacity=1;toastT=3.5;}
function pickSpot(r0,r1){
  var x,z,ok,t=0;r0=r0||16;r1=r1||32;
  do{
    var a=Math.random()*6.283,r=r0+Math.random()*(r1-r0);
    x=P.x+Math.sin(a)*r;z=P.z+Math.cos(a)*r;
    ok=SF.inside(x,z);
    for(var c=0;c<colliders.length&&ok;c++)if(dk(colliders[c],x,z)<2.5)ok=false;
    t++;
  }while(!ok&&t<80);
  return {x:x,z:z};
}
function mkFlare(){
  var g=new THREE.Group();
  var stk=new THREE.Mesh(new THREE.CylinderGeometry(.04,.04,.34,8),mat(0xc62828));stk.rotation.z=Math.PI/2;g.add(stk);
  var bd=new THREE.Mesh(new THREE.CylinderGeometry(.045,.045,.06,8),mat(0xeeeeee));bd.rotation.z=Math.PI/2;bd.position.x=-.06;g.add(bd);
  var tp=new THREE.Mesh(new THREE.SphereGeometry(.07,8,6),new THREE.MeshBasicMaterial({color:0xfff1a8}));tp.position.x=.19;g.add(tp);
  return {g:g,tip:tp};
}
// item sinalizador no mapa
var pk=[],pkQ=[],flares=0,thr=null,thEl=document.getElementById('throw');
function updThr(){thEl.style.display=flares>0?'flex':'none';thEl.innerHTML='JOGAR<br>🔴×'+flares;}
function addPick(){
  var s=pickSpot(10,45),f=mkFlare(),h=new THREE.Group();
  f.g.scale.setScalar(2.2);h.add(f.g);
  var b=new THREE.Mesh(new THREE.CylinderGeometry(.15,.15,16,8,1,true),new THREE.MeshBasicMaterial({color:0xffcc33,transparent:true,opacity:.25,blending:THREE.AdditiveBlending,depthWrite:false,side:THREE.DoubleSide}));
  b.position.y=8;h.add(b);h.position.set(s.x,gh(s.x,s.z),s.z);scene.add(h);
  pk.push({h:h,f:f.g,x:s.x,z:s.z});
}
function stepPick(dt,t){
  var i,near=null,nd=1e9;
  for(i=pk.length-1;i>=0;i--){
    var q=pk[i],d=Math.hypot(q.x-P.x,q.z-P.z);
    q.f.rotation.y+=dt*2;q.f.position.y=.9+Math.sin(t*3+i)*.15;
    if(!P.dead&&d<1.6&&flares<3){scene.remove(q.h);pk.splice(i,1);flares++;pkQ.push(200);updThr();toast('🔴 Sinalizador pego!<br>Toque em JOGAR (ou tecla G)');continue;}
    if(d<nd){nd=d;near=q;}
  }
  for(i=pkQ.length-1;i>=0;i--){pkQ[i]-=dt;if(pkQ[i]<=0){pkQ.splice(i,1);addPick();}}
  if(!dr){
    if(near&&flares===0&&!thr){
      var rel=adiff(P.yaw,Math.atan2(-(near.x-P.x),-(near.z-P.z))),n=Math.round(rel/(Math.PI/4));
      dropEl.style.display='block';dropEl.textContent='🔴 Sinalizador · '+Math.round(nd)+' m '+ARR[(n+8)%8];
    }else dropEl.style.display='none';
  }
}
function throwFlare(){
  if(flares<1||thr||P.dead)return;
  if(dr){toast('Já existe um airdrop ativo');return;}
  flares--;updThr();adsOn=false;
  var f=mkFlare();f.g.scale.setScalar(1.6);cam.add(f.g);f.g.position.set(.22,-.3,-.45);
  thr={t:0,f:f,fly:0};gun.visible=false;
}
function landFlare(){
  var h=thr.f.g,s={x:Math.max(-210,Math.min(210,h.position.x)),z:Math.max(-305,Math.min(305,h.position.z))};
  for(var i=0;i<colliders.length;i++)if(!colliders[i].hi)pushK(colliders[i],s,2);
  h.rotation.set(0,h.rotation.y,0);var f=thr.f;thr=null;spawnDrop(s,f);
}
var _v=new THREE.Vector3();
function stepThrow(dt,t){
  if(!thr)return;
  var h=thr.f.g,k;thr.t+=dt;
  if(!thr.fly){
    if(thr.t<.28){k=thr.t/.28;h.position.set(.22+.08*k,-.3+.1*k,-.45+.22*k);h.rotation.set(0,0,.9*k);}
    else{k=Math.min(1,(thr.t-.28)/.14);h.position.set(.3-.1*k,-.2-.05*k,-.23-.4*k);h.rotation.set(0,0,.9-1.1*k);}
    if(thr.t>=.42){
      cam.updateMatrixWorld(true);h.getWorldPosition(_v);cam.remove(h);h.scale.setScalar(1.2);scene.add(h);h.position.copy(_v);
      thr.v=new THREE.Vector3(0,0,-1).applyQuaternion(cam.quaternion).multiplyScalar(12);thr.v.y+=4.5;
      thr.fly=1;thr.b=0;thr.t=0;gun.visible=true;
    }
    return;
  }
  var v=thr.v,p=h.position;v.y-=20*dt;p.addScaledVector(v,dt);h.rotation.z+=dt*16;h.rotation.x+=dt*5;
  for(var i=0;i<colliders.length;i++){
    var c=colliders[i];if(c.hx!==undefined)continue;var cx=p.x-c.x,cz=p.z-c.z,cd=Math.hypot(cx,cz);
    if(cd<c.r+.1&&cd>0&&p.y<4){p.x=c.x+cx/cd*(c.r+.1);p.z=c.z+cz/cd*(c.r+.1);var dn=(v.x*cx+v.z*cz)/cd;v.x-=1.6*dn*cx/cd;v.z-=1.6*dn*cz/cd;v.x*=.6;v.z*=.6;}
  }
  var g6=gh(p.x,p.z)+.06;if(p.y<=g6){
    p.y=g6;
    if(thr.b<2&&v.y<-1.5){v.y*=-.38;v.x*=.55;v.z*=.55;thr.b++;}else{landFlare();return;}
  }
  if(thr.t>5)landFlare();
}
updThr();addPick();
function spawnDrop(s,f){
  var fl2=f.g,tip=f.tip;
  var beam=new THREE.Mesh(new THREE.CylinderGeometry(.12,.5,60,10,1,true),new THREE.MeshBasicMaterial({color:0xff3322,transparent:true,opacity:.22,blending:THREE.AdditiveBlending,depthWrite:false,side:THREE.DoubleSide}));
  beam.position.y=30;fl2.add(beam);
  var gy9=gh(s.x,s.z);fl2.position.set(s.x,gy9+.06,s.z);
  // caixa do airdrop
  var cr=new THREE.Group();
  var body=new THREE.Mesh(new THREE.BoxGeometry(1.2,.9,1.2),mat(0x4b5d2a));body.position.y=.45;cr.add(body);
  var band2=new THREE.Mesh(new THREE.BoxGeometry(1.24,.12,1.24),mat(0xffd600));band2.position.y=.45;cr.add(band2);
  var lidP=new THREE.Group();lidP.position.set(0,.9,-.6);
  var lid=new THREE.Mesh(new THREE.BoxGeometry(1.24,.12,1.24),mat(0x3b4a20));lid.position.set(0,.06,.62);lidP.add(lid);cr.add(lidP);
  var ind=new THREE.Mesh(new THREE.OctahedronGeometry(.18),new THREE.MeshBasicMaterial({color:0xffd600}));ind.position.y=1.7;cr.add(ind);
  // paraquedas
  var pc=new THREE.Group();
  var dome=new THREE.Mesh(new THREE.SphereGeometry(2.6,14,8,0,Math.PI*2,0,Math.PI/2),new THREE.MeshLambertMaterial({color:0xff7043,side:THREE.DoubleSide}));
  dome.scale.y=.7;dome.position.y=3.6;pc.add(dome);
  var lp=[];
  [[-1,-1],[1,-1],[1,1],[-1,1]].forEach(function(q){lp.push(q[0]*.55,.9,q[1]*.55,q[0]*1.84,3.6,q[1]*1.84);});
  var lg=new THREE.BufferGeometry();lg.setAttribute('position',new THREE.Float32BufferAttribute(lp,3));
  pc.add(new THREE.LineSegments(lg,new THREE.LineBasicMaterial({color:0xffffff})));
  cr.add(pc);
  cr.position.set(s.x,70,s.z);scene.add(cr);
  // fumaça do sinalizador (pool)
  var sm=[];
  for(var i=0;i<32;i++){
    var mm=new THREE.Mesh(smokeGeo,new THREE.MeshBasicMaterial({color:0xff4433,transparent:true,opacity:0,depthWrite:false}));
    mm.visible=false;scene.add(mm);sm.push({m:mm,on:0,l:0,L:3,vx:0,vz:0});
  }
  dr={gy:gy9,x:s.x,z:s.z,fl:fl2,tip:tip,cr:cr,pc:pc,lidP:lidP,ind:ind,sm:sm,y:70,state:'fall',age:0,em:0,pcT:0,ot:0,k:null};var rr=Math.random();dr.tp=rr<.55?'common':(rr<.88?'military':'special');band2.material.color.setHex(dr.tp==='common'?0xffd600:(dr.tp==='military'?0x66bb6a:0xab47bc));
  toast('🔴 Sinalizador no chão!<br>Airdrop a caminho 🪂');
}
function emitSmoke(){
  for(var i=0;i<dr.sm.length;i++){
    var s=dr.sm[i];
    if(!s.on){
      s.on=1;s.l=0;s.L=3+Math.random();s.vx=(Math.random()-.4)*.6;s.vz=(Math.random()-.5)*.6;
      s.m.visible=true;s.m.position.set(dr.x+(Math.random()-.5)*.1,dr.gy+.2,dr.z+(Math.random()-.5)*.1);
      return;
    }
  }
}
function endDrop(){
  scene.remove(dr.fl);scene.remove(dr.cr);
  for(var i=0;i<dr.sm.length;i++){scene.remove(dr.sm[i].m);dr.sm[i].m.material.dispose();}
  var ci=colliders.indexOf(dr.k);if(ci>=0)colliders.splice(ci,1);
  flareL.intensity=0;dr=null;nextDrop=110+Math.random()*60;
  dropEl.style.display='none';actEl.style.display='none';
}
function openCrate(){
  if(!dr||dr.state!=='ready'||P.dead)return;
  if(Math.hypot(P.x-dr.x,P.z-dr.z)>3.4)return;
  dr.state='open';dr.ot=0;
  var T=dr.tp,nw=T==='special'?2:1,got2=[],pool=Object.keys(WP).filter(function(k){return inv.indexOf(k)<0;});
  while(got2.length<nw&&pool.length)got2.push(pool.splice(Math.random()*pool.length|0,1)[0]);
  got2.forEach(function(k){inv.push(k);});
  var mg=T==='special'?4:(T==='military'?3:1.5),L=['🔫 munição'];
  for(var k2 in AM)if(inv.indexOf(k2)>=0)AM[k2].res=Math.min(AM[k2].mag*8,AM[k2].res+Math.ceil(AM[k2].mag*mg));
  if(T!=='common'){P.ar=Math.max(P.ar,T==='special'?100:70);P.hm=Math.max(P.hm,T==='special'?100:60);L.push('🛡 colete','⛑ capacete');}
  kits+=T==='special'?2:1;L.push('🩹 kit médico');
  toast('📦 '+(got2.length?got2.map(function(k){return WP[k].n;}).join(' + ')+'<br>':'')+L.join(' · '));
  if(got2.length)equip(inv.indexOf(got2[0]));
  hudHp();
  renderInv();
  actEl.style.display='none';
  for(var i=0;i<3;i++)burst(new THREE.Vector3(dr.x,1,dr.z),spM);
}
function stepDrop(dt,t){
  if(toastT>0){toastT-=dt;if(toastT<=0)toastEl.style.opacity=0;}
  if(!dr){
    flareL.intensity=0;
    return;
  }
  dr.age+=dt;
  // sinalizador: luz, ponta e fumaça
  flareL.position.set(dr.x,dr.gy+.8,dr.z);
  flareL.intensity=1.6+Math.sin(t*30)*.4+Math.random()*.3;
  dr.tip.scale.setScalar(1+Math.random()*.4);
  dr.em-=dt;if(dr.em<=0){dr.em=.12;emitSmoke();}
  for(var i=0;i<dr.sm.length;i++){
    var s=dr.sm[i];if(!s.on)continue;
    s.l+=dt;var u=s.l/s.L;
    s.m.position.x+=(s.vx+.5)*dt;s.m.position.y+=2.2*dt;s.m.position.z+=s.vz*dt;
    s.m.scale.setScalar(.3+u*2.2);s.m.material.opacity=.55*(1-u);
    if(u>=1){s.on=0;s.m.visible=false;}
  }
  // queda
  if(dr.state==='fall'){
    var sp=Math.max(3,Math.min(7,dr.y*.5));dr.y-=sp*dt;
    var f=Math.min(1,dr.y/25);
    dr.cr.position.set(dr.x+Math.sin(dr.age*1.3)*1.4*f,Math.max(dr.gy,dr.y),dr.z+Math.cos(dr.age*1.1)*f);
    dr.cr.rotation.z=Math.sin(dr.age*1.3)*.08*f;dr.cr.rotation.x=Math.cos(dr.age*1.1)*.06*f;
    if(dr.y<=dr.gy){
      dr.y=dr.gy;dr.state='ready';dr.cr.position.set(dr.x,dr.gy,dr.z);dr.cr.rotation.set(0,0,0);
      dr.k={x:dr.x,z:dr.z,r:.9,b:-50,t:dr.gy+.9};colliders.push(dr.k);
      dr.pcT=1.6;
      burst(new THREE.Vector3(dr.x,.3,dr.z),duM);burst(new THREE.Vector3(dr.x,.3,dr.z),duM);
      toast('📦 Airdrop '+({common:'comum',military:'militar',special:'ESPECIAL'})[dr.tp]+' chegou!');
    }
  }
  if(dr.state==='ready'||dr.state==='open'){
    if(dr.pcT>0){   // paraquedas desaba
      dr.pcT-=dt;var s2=Math.max(.001,dr.pcT/1.6);
      dr.pc.scale.set(s2,s2*.5,s2);
      if(dr.pcT<=0)dr.cr.remove(dr.pc);
    }
    dr.ind.rotation.y+=dt*2;dr.ind.position.y=1.7+Math.sin(t*3)*.12;
  }
  var dx=dr.x-P.x,dz=dr.z-P.z,d=Math.hypot(dx,dz);
  if(dr.state==='ready'){
    var show=d<3.2&&!P.dead;
    actEl.style.display=show?'block':'none';
    if(dr.age>150){endDrop();return;}   // ninguém pegou: some
  }
  if(dr.state==='open'){
    dr.ot+=dt;dr.lidP.rotation.x=-Math.min(1.9,dr.ot*5);
    dr.ind.visible=false;
    if(dr.ot>3.5){endDrop();return;}
  }
  // indicador de distância e direção
  if(dr.state!=='open'){
    var rel=adiff(P.yaw,Math.atan2(-dx,-dz)),n=Math.round(rel/(Math.PI/4));
    dropEl.style.display='block';
    dropEl.textContent=(dr.state==='fall'?'🪂 Airdrop caindo · ':'📦 Airdrop · ')+Math.round(d)+' m '+ARR[(n+8)%8];
  }else dropEl.style.display='none';
}

// === NOVOS SISTEMAS: munição, mira, stamina, cura, qualidade ===
var AM={ak:{mag:30,res:90,cur:30,rt:2.2},pist:{mag:15,res:60,cur:15,rt:1.5},smg:{mag:30,res:90,cur:30,rt:2},shot:{mag:8,res:24,cur:8,rt:2.8},snip:{mag:5,res:15,cur:5,rt:3.2},lmg:{mag:60,res:180,cur:60,rt:3.5},rev:{mag:6,res:36,cur:6,rt:2.2},dmr:{mag:10,res:40,cur:10,rt:2.4},knife:{mag:0,res:0,cur:0,rt:1},bat:{mag:0,res:0,cur:0,rt:1},sword:{mag:0,res:0,cur:0,rt:1},pan:{mag:0,res:0,cur:0,rt:1}};
var rl=0,rd=0,lastNo=0,ads=0,adsOn=false,scoped=false,crouch=false,sprT=false,spr=false,sprLock=false;
var jumpReq=false,py=0,pv=0,landK=0,ch=0,kits=1,healT=0,gq=1,lastA='';
var QN=['Baixo','Médio','Alto'];
var scopeEl=document.getElementById('scope'),crossEl=document.getElementById('cross'),staEl=document.getElementById('stabar'),ammoEl=document.getElementById('ammo');
var bA=document.querySelector('[data-act=ads]'),bC=document.querySelector('[data-act=crouch]'),bS=document.querySelector('[data-act=spr]');
try{gq=+localStorage.getItem('m3dq');if(!(gq>=0&&gq<=2))gq=1;}catch(e){gq=1;}
function applyQ(){R.setPixelRatio(ST.pr||Math.min(devicePixelRatio||1,[1,1.5,2][gq])*DYN);R.setSize(innerWidth,innerHeight);scene.fog.far=ST.fog||[50,70,90][gq];try{localStorage.setItem('m3dq',gq);}catch(e){}if(MPX.shadowQ)MPX.shadowQ();}
function cycleQ(){gq=(gq+1)%3;applyQ();toast('Gráficos: '+QN[gq]);}
applyQ();
function startReload(){
  var A=AM[cw];
  if(rl>0||P.dead||A.cur>=A.mag)return;
  if(A.res<=0){toast('Sem munição reserva!');return;}
  rl=A.rt;
}
function useKit(){
  if(P.dead||healT>0)return;
  if(P.hp>=100){toast('Vida já está cheia');return;}
  if(kits<1){toast('Sem kits médicos');return;}
  healT=1.6;toast('🩹 Usando kit médico...');
}
function spdNow(l,dt){
  var want=(keys.ShiftLeft||keys.ShiftRight||sprT)&&l>.1&&!crouch&&!adsOn&&fireT===null&&!mouseFire&&P.sta>0&&!sprLock&&!P.dead;
  spr=!!want;
  if(spr){P.sta=Math.max(0,P.sta-22*dt);if(P.sta<=0){sprLock=true;sprT=false;}}
  else P.sta=Math.min(100,P.sta+(l>.1?12:22)*dt);
  if(sprLock&&P.sta>=30)sprLock=false;
  return crouch?3:(adsOn?3.6:(spr?9.5:6));
}
var fcnt=0,_am=new THREE.Vector3(),_at=new THREE.Vector3();
function stepPl(dt){
  if(P.dead){adsOn=false;crouch=false;rl=0;healT=0;}
  if(jumpReq&&py<=0&&!P.dead&&!crouch)pv=6.2;
  jumpReq=false;
  pv-=18*dt;py+=pv*dt;
  if(py<=0){if(pv<-5)landK=.12;py=0;pv=0;}
  landK*=Math.exp(-dt*9);
  ch+=((crouch?.7:0)-ch)*Math.min(1,dt*10);
  ads+=((adsOn?1:0)-ads)*Math.min(1,dt*10);
  var sn=cw==='snip',scp=ads>.85&&sn;
  if(scp!==scoped){scoped=scp;scopeEl.style.display=scp?'block':'none';if(!(thr&&!thr.fly))gun.visible=!scp;}
  var tf=(ST.fov+(spr?5:0))*(1-ads*(sn?.72:.3));
  if(Math.abs(tf-cam.fov)>.02){cam.fov+=(tf-cam.fov)*Math.min(1,dt*12);cam.updateProjectionMatrix();}
  if(MPX.tpsOn&&MPX.tpsOn()){
    if(((fcnt++)&3)===0&&!WP[cw].mel&&MPX.aim)MPX.aim(_am,_at,0);
    var rs=(1.5-ads*.7)*(1+Math.min(1,pSpd/9)*.4)+kick*.12;
    crossEl.style.transform='scale('+rs.toFixed(2)+')';crossEl.style.opacity=ads>0?1:.85;
    crossEl.style.borderColor=(MPX.aimE&&!WP[cw].mel)?'#ff3b30':'rgba(255,255,255,.9)';
    crossEl.style.display=WP[cw].mel?'none':'';
  }else{crossEl.style.transform='';crossEl.style.borderColor='';crossEl.style.opacity=ads>.5?.35:1;}
  if(rl>0){rl-=dt;if(rl<=0){rl=0;var A=AM[cw],n=Math.min(A.mag-A.cur,A.res);A.cur+=n;A.res-=n;}}
  rd=rl>0?Math.sin(Math.PI*(1-rl/AM[cw].rt)):0;
  if(healT>0){healT-=dt;if(healT<=0){P.hp=Math.min(100,P.hp+35);kits--;hudHp();toast('🩹 +35 de vida');}}
  staEl.firstChild.style.width=P.sta+'%';
  var a=AM[cw],st=WP[cw].n+'  '+(rl>0?'↻ recarregando':(WP[cw].mel?'corpo a corpo':a.cur+' / '+a.res))+'  🩹'+kits;
  if(st!==lastA){lastA=st;ammoEl.textContent=st;}
  bA.classList.toggle('on',adsOn);bC.classList.toggle('on',crouch);bS.classList.toggle('on',sprT);
}
var clock=new THREE.Clock();
function loop(){
  requestAnimationFrame(loop);
  var rawDt=clock.getDelta(),dt=Math.min(rawDt,.05),t=clock.elapsedTime;adaptRes(rawDt);
  if(inMenu){MPX.menuFrame(dt,t);return;}
  if(paused&&!MPX.on()){MPX.sky();R.render(scene,cam);return;}
  var ix=jx+((keys.KeyD||keys.ArrowRight)?1:0)-((keys.KeyA||keys.ArrowLeft)?1:0);
  var iy=jy+((keys.KeyS||keys.ArrowDown)?1:0)-((keys.KeyW||keys.ArrowUp)?1:0);
  if(P.dead){ix=iy=0;}var l=Math.hypot(ix,iy);if(l>1){ix/=l;iy/=l;}
  carIn.thr=Math.max(-1,Math.min(1,-iy));carIn.str=Math.max(-1,Math.min(1,ix));carIn.hb=(fireT!==null||mouseFire||keys.Space)?1:0;
  ffTick(dt);RF.t+=dt;stepCars(dt,t);
  if(vm==='foot'){
  var sp=spdNow(l,dt),sy=Math.sin(P.yaw),cy=Math.cos(P.yaw);
  var vx=(ix*cy+iy*sy)*sp*dt,vz=(-ix*sy+iy*cy)*sp*dt;
  P.x+=vx;P.z+=vz;
  for(var i=0;i<colliders.length;i++){
    var c=colliders[i];if(P.gy+1.75>c.b&&P.gy+.05<c.t&&Math.abs(c.x-P.x)<c.r+.6&&Math.abs(c.z-P.z)<c.r+.6)pushK(c,P,.4);
  }
  for(var cj=0;cj<cars.length;cj++)carPush(cars[cj],P,.4);
  SF.clamp(P);
  var bob=(l>0.1&&!(MPX.tpsOn&&MPX.tpsOn()))?Math.sin(t*(spr?14:10))*(spr?.09:.06):0;
  stepPl(dt);
  P.gy+=(floorH(P.x,P.z,P.gy)-P.gy)*Math.min(1,dt*18);cam.position.set(P.x,P.gy+1.7+bob-ch+py-landK,P.z);
  cam.rotation.set(P.pitch,P.yaw,0,'YXZ');
  kick*=Math.exp(-dt*16);
  var w=l>.1?1:0;
  gun.position.set(gx*(1-ads)+Math.cos(t*5)*.008*w*(1-ads),gy+(-.095-gy)*ads+Math.sin(t*10)*.006*w+Math.sin(t*1.5)*.002+kick*.012-rd*.18,gz+.08*ads+kick*.05);
  gun.rotation.set(kick*.07+rd*.9,.05*(1-ads),0);
  cam.updateMatrixWorld(true);
  cool-=dt;
  if(!P.dead&&!(thr&&!thr.fly)&&(fireT!==null||mouseFire||keys.Space||keys.KeyF||keys.Enter||queued)&&cool<=0&&(!ST.auto||!MPX.fh||queued)){var Wf=WP[cw],nowF=performance.now();cool=Wf.rate;queued=0;if(nowF-lastShotMs>=Wf.rate*1000*.85){lastShotMs=nowF;try{shoot();}catch(errS){console.error(errS);}}}MPX.fh=(fireT!==null||mouseFire||keys.Space||keys.KeyF||keys.Enter);
  if(flashT>0){flashT-=dt;if(flashT<=0)flash.visible=false;}
  fl.intensity=flashT>0?1.8:0;
  }else stepVeh(dt);
  updCarUI();
  stepFx(dt);
  stepEnemies(dt,t);stepExt(dt,t);
  stepDrop(dt,t);stepPick(dt,t);stepThrow(dt,t);stepWp(dt,t);
  for(var k=coins.length-1;k>=0;k--){
    var m2=coins[k];m2.rotation.y+=dt*2;m2.position.y=m2.bY+Math.sin(t*2+k)*.2;
    if(Math.hypot(m2.position.x-P.x,m2.position.z-P.z)<1.3){
      scene.remove(m2);coins.splice(k,1);got++;cash+=150;
      hud.textContent=got===TOTAL?'🎉 Você pegou todas!':'⭐ '+got+' / '+TOTAL;
    }
  }
  if(shk>.02){cam.position.x+=(Math.random()-.5)*shk*.5;cam.position.y+=(Math.random()-.5)*shk*.5;cam.position.z+=(Math.random()-.5)*shk*.5;shk*=Math.exp(-dt*3.5);}else shk=0;
  MPX.tick(dt,t);MPX.sky();MPX.cam(1);cullStep();sTick();R.render(scene,cam);MPX.cam(0);
}
(function(){
var $=function(i){return document.getElementById(i);};
var mpEl=$('mp'),pauseEl=$('pause'),feedEl=$('feed'),pcount=$('pcount'),hintEl=$('hint'),nameEl=$('mp-name'),oversEl=$('overs'),hintT=0;
var zinfo=document.createElement('div');zinfo.id='zinfo';zinfo.hidden=true;document.body.appendChild(zinfo);
var mp={active:false,host:false,joining:false,started:false,code:'',peer:null,hostConn:null,conns:{},myId:'',opts:{pvp:false,bots:true,zm:false},players:{},rp:{},nextId:0,nextIdx:0,sendT:0,pingT:0,ping:0,prot:0,lastBy:null,lastByT:0,pz:0,fg:0};
var rbul=[],feedL=[],optMode='coop',optBots=true,tmpV=new THREE.Vector3();
function esc(s){return String(s).replace(/[&<>"']/g,function(c){return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c];});}
function r2(v){return Math.round(v*100)/100;}function r1(v){return Math.round(v*10)/10;}
function cleanName(n){n=String(n==null?'':n).replace(/[<>&"'`]/g,'').trim().slice(0,12);return n||'Jogador';}
function note(id,m){$(id).textContent=m||'';}
var panels=['home','create','join','lobby','custom','ward'];
try{nameEl.value=localStorage.getItem('m3dn')||'';}catch(e){}
function getName(){var n=nameEl.value.trim()?cleanName(nameEl.value):'Jogador'+(10+(Math.random()*89|0));nameEl.value=n;try{localStorage.setItem('m3dn',n);}catch(e){}return n;}
function goFS(){
  try{if(!matchMedia('(pointer:coarse)').matches||document.fullscreenElement)return;
    var d=document.documentElement,lock=function(){try{screen.orientation.lock('landscape').catch(function(){});}catch(e){}};
    var p=(d.requestFullscreen||d.webkitRequestFullscreen||function(){}).call(d);
    if(p&&p.then)p.then(lock).catch(lock);else lock();}catch(e){}
}
mpEl.addEventListener('click',goFS,true);

// ===== personalização =====
var SHIRT=[0xe53935,0x1e88e5,0x43a047,0xfdd835,0x8e24aa,0xfb8c00,0x00acc1,0xd81b60,0x37474f,0xf5f5f5,0x212121,0x556b2f];
var PANTS=[0x2b2f36,0x1a237e,0x4e342e,0x546e7a,0x33691e,0x212121,0xb0a080,0xeeeeee];
var SKINS=[0xffdbb0,0xf1c27d,0xd9a77c,0xc68642,0x8d5524,0x5c3a21,0x8ed081,0x7fb3ff];
var ACCC=[0x212121,0xf5f5f5,0xe53935,0x1e88e5,0xfdd835,0x43a047,0x8e24aa,0xffc107];
var HATS=['Nenhum','Boné','Capacete','Cowboy','Cartola','Gorro','Coroa'],ACCS=['Nenhum','Óculos','Máscara','Bandana','Viseira'];
var PRESETS=[{n:'🪖 Soldado',s:{sh:11,pa:3,sk:2,ha:2,ac:0,hc:0,bp:1}},{n:'🥷 Ninja',s:{sh:10,pa:5,sk:1,ha:0,ac:3,hc:0,bp:0}},{n:'👮 Policial',s:{sh:1,pa:1,sk:1,ha:1,ac:1,hc:0,bp:0}},{n:'🤠 Cowboy',s:{sh:0,pa:2,sk:3,ha:3,ac:3,hc:2,bp:0}},{n:'🧑‍🚀 Astronauta',s:{sh:9,pa:7,sk:2,ha:2,ac:4,hc:1,bp:1}},{n:'👑 Rei',s:{sh:4,pa:0,sk:1,ha:6,ac:0,hc:7,bp:0}}];
function defSk(){return {sh:Math.random()*SHIRT.length|0,pa:0,sk:1+(Math.random()*4|0),ha:0,ac:0,hc:0,bp:0};}
function cleanSk(s){var d={sh:SHIRT.length,pa:PANTS.length,sk:SKINS.length,ha:HATS.length,ac:ACCS.length,hc:ACCC.length,bp:2},o={};for(var k in d){var v=s&&+s[k];o[k]=(v>=0&&v<d[k])?(v|0):0;}if(window.OFX&&s&&s.o){var q=OFX.clean(s.o);if(q)o.o=q;}return o;}
var rawSk=null;try{rawSk=JSON.parse(localStorage.getItem('m3dsk')||'null');}catch(e){}
var mySkv=rawSk?cleanSk(rawSk):defSk();
function saveSk(){try{localStorage.setItem('m3dsk',JSON.stringify(mySkv));}catch(e){}}
function skToC(s){s=cleanSk(s);return {shirt:SHIRT[s.sh],pants:PANTS[s.pa],skin:SKINS[s.sk],hat:s.ha,acc:s.ac,accCol:ACCC[s.hc],bp:s.bp};}

var AGC={};
function agS(r){var k='s'+r;return AGC[k]||(AGC[k]=new THREE.SphereGeometry(r,14,10));}
function agC(a,b,h){var k='c'+a+'_'+b+'_'+h;return AGC[k]||(AGC[k]=new THREE.CylinderGeometry(a,b,h,14));}
function agB(w,h,d){var k='b'+w+'_'+h+'_'+d;return AGC[k]||(AGC[k]=new THREE.BoxGeometry(w,h,d));}
function agH(r){var k='h'+r;return AGC[k]||(AGC[k]=new THREE.SphereGeometry(r,14,8,0,6.2832,0,1.25));}
// === PERSONAGEM MUSCULOSO (estilo Free Fire): tronco em V, deltoides, bíceps, coxas e panturrilhas grossas ===
function mkAvatarC(c){
  var av=new THREE.Group();av.rotation.order='YXZ';var body=new THREE.Group();av.add(body);var LT=!!c.lite;
  var shd=function(h,f){return new THREE.Color(h).multiplyScalar(f).getHex();};
  var cm=mat(c.shirt),cd=mat(shd(c.shirt,.7)),pm=mat(c.pants),pd=mat(shd(c.pants,.68)),sk=mat(c.skin),sd=mat(shd(c.skin,.84)),
      dk=mat(0x1b1d21),bt=mat(0x2b2118),gm2=mat(0x23262b),ac=mat(c.accCol||0x212121),hr=mat(0x1c1511),wh=new THREE.MeshBasicMaterial({color:0xffffff});
  function b(w,h,d,m,x,y,z,par,rz){var q=new THREE.Mesh(agB(w,h,d),m);q.position.set(x,y,z);if(rz)q.rotation.z=rz;par.add(q);return q;}
  function cy(r1,r2,h,m,x,y,z,par,sx,sz){var q=new THREE.Mesh(agC(r1,r2,h),m);q.position.set(x,y,z);if(sx)q.scale.set(sx,1,sz||sx);par.add(q);return q;}
  function sp(r,sx,sy,sz,m,x,y,z,par){var q=new THREE.Mesh(agS(r),m);q.scale.set(sx,sy,sz);q.position.set(x,y,z);par.add(q);return q;}
  // pernas (coxa + quadríceps, panturrilha, bota)
  var lL=new THREE.Group(),lR=new THREE.Group();lL.position.set(-.15,.88,0);lR.position.set(.15,.88,0);body.add(lL);body.add(lR);
  [[lL,-1],[lR,1]].forEach(function(q){var l=q[0],s=q[1];
    cy(.165,.12,.48,pm,0,-.25,0,l);sp(.12,1.05,1.9,1.15,pm,0,-.22,-.03,l);
    cy(.115,.085,.4,pm,0,-.66,0,l);
    cy(.1,.108,.2,bt,0,-.77,0,l);b(.2,.1,.33,bt,0,-.82,-.05,l);b(.21,.035,.35,dk,0,-.865,-.05,l);
    if(!LT){b(.06,.18,.16,pd,s*.15,-.3,.02,l);sp(.085,1.05,1.5,1.1,pm,0,-.58,.04,l);b(.15,.1,.05,dk,0,-.47,-.11,l);}
  });
  // tronco em V
  var up=new THREE.Group();up.position.y=.88;body.add(up);
  sp(.2,1.15,.8,.85,pm,0,-.02,0,up);
  cy(.3,.2,.64,cm,0,.33,0,up,1.22,.72);
  cy(.205,.205,.07,dk,0,.05,0,up,1.26,.74);
  if(!LT){
    sp(.15,1.2,.9,.55,cm,-.14,.45,-.15,up);sp(.15,1.2,.9,.55,cm,.14,.45,-.15,up);
    b(.07,.5,.02,dk,-.12,.34,-.205,up,.08);b(.07,.5,.02,dk,.12,.34,-.205,up,-.08);
    b(.07,.06,.02,mat(0xd4a017),0,.05,-.157,up);
    sp(.12,1.5,.6,.85,cm,-.17,.63,.02,up);sp(.12,1.5,.6,.85,cm,.17,.63,.02,up);
  }
  // cabeça, pescoço grosso, rosto marcado
  var hd=new THREE.Group();hd.position.set(0,.84,0);up.add(hd);
  cy(.085,.1,.15,sk,0,-.14,0,hd);
  sp(.135,.95,1.1,1,sk,0,0,0,hd);sp(.105,1.1,.7,1,sk,0,-.075,-.02,hd);
  if(!LT){
    sp(.03,.5,1.2,.8,sk,-.125,0,0,hd);sp(.03,.5,1.2,.8,sk,.125,0,0,hd);b(.032,.04,.03,sd,0,-.015,-.135,hd);
    [-1,1].forEach(function(s){b(.045,.028,.012,wh,s*.052,.025,-.128,hd);b(.022,.022,.012,dk,s*.052,.025,-.134,hd);b(.075,.018,.02,hr,s*.052,.062,-.126,hd,s*.22);});
    var hair=new THREE.Mesh(agH(.142),hr);hair.scale.set(.98,1.12,1.08);hair.position.set(0,.01,.005);hd.add(hair);
    b(.2,.05,.06,hr,0,.12,-.1,hd);sp(.13,1,.8,.6,hr,0,-.02,.07,hd);
  }
  if(c.hat===1){b(.3,.07,.3,ac,0,.16,0,hd);b(.2,.03,.14,ac,0,.13,-.2,hd);}
  else if(c.hat===2){b(.34,.2,.34,ac,0,.15,0,hd);b(.2,.03,.05,dk,0,.06,-.17,hd);}
  else if(c.hat===3){cy(.32,.32,.02,ac,0,.14,0,hd);cy(.14,.16,.17,ac,0,.22,0,hd);}
  else if(c.hat===4){cy(.22,.22,.02,ac,0,.14,0,hd);cy(.13,.13,.3,ac,0,.29,0,hd);}
  else if(c.hat===5){cy(.16,.17,.12,ac,0,.17,0,hd);b(.05,.05,.05,ac,0,.25,0,hd);}
  else if(c.hat===6){var gld=mat(0xffc107);cy(.15,.17,.1,gld,0,.17,0,hd);for(var i=-1;i<=1;i++)b(.05,.08,.05,gld,i*.09,.25,0,hd);}
  if(c.acc===1)b(.28,.05,.02,dk,0,.03,-.14,hd);
  else if(c.acc===2)b(.27,.13,.03,ac,0,-.06,-.145,hd);
  else if(c.acc===3)b(.28,.09,.28,ac,0,-.07,0,hd);
  else if(c.acc===4)b(.28,.11,.02,mat(0x66ccff),0,.03,-.14,hd);
  if(c.bp)b(.36,.46,.2,ac,0,.33,.3,up);
  // braços de fisiculturista segurando a arma
  var aim=new THREE.Group();aim.position.set(0,.54,0);up.add(aim);
  var aL=new THREE.Group(),aR=new THREE.Group();aL.rotation.order=aR.rotation.order='YXZ';
  aL.position.x=-.38;aR.position.x=.38;aL.rotation.set(Math.PI/2,-.5,0);aR.rotation.set(Math.PI/2,.5,0);aim.add(aL);aim.add(aR);
  [aL,aR].forEach(function(a){
    sp(.14,1.05,1.05,1.05,sk,0,-.01,0,a);
    cy(.118,.088,.32,sk,0,-.19,0,a);sp(.1,1.05,1.4,1.2,sk,0,-.17,-.02,a);
    cy(.088,.062,.28,sk,0,-.45,0,a);
    b(.115,.12,.115,dk,0,-.62,0,a);
    if(!LT){cy(.092,.092,.05,ac,0,-.3,0,a);sp(.07,1.1,1.35,1,sk,0,-.4,0,a);}
  });
  var gn=new THREE.Group();gn.position.set(0,-.04,-.45);aim.add(gn);
  b(.07,.11,.6,gm2,0,0,0,gn);b(.035,.035,.32,dk,0,.025,-.44,gn);b(.05,.16,.07,dk,0,-.12,.06,gn);b(.06,.1,.2,dk,0,-.015,.36,gn);
  return {av:av,body:body,up:up,hd:hd,aL:aL,aR:aR,lL:lL,lR:lR,aim:aim,gn:gn};
}
function mkPAv(c,s){return(window.CJ&&CJ.ready)?CJ.make({},s&&s.o):mkAvatarC(c);}
var cjRe=function(){try{if(selfA){scene.remove(selfA.root);selfA=null;}for(var id in mp.rp)rmRemote(id);if(stgMode)stageRebuild();}catch(e){}};
if(window.CJ)CJ.onReady(cjRe);if(window.OFX)OFX.onReady(cjRe);
function mkTag(name){
  var c=document.createElement('canvas');c.width=256;c.height=64;var x=c.getContext('2d');
  x.font='bold 30px system-ui,sans-serif';x.textAlign='center';x.textBaseline='middle';x.lineWidth=6;x.strokeStyle='rgba(0,0,0,.75)';x.strokeText(name,128,32);x.fillStyle='#fff';x.fillText(name,128,32);
  var s=new THREE.Sprite(new THREE.SpriteMaterial({map:new THREE.CanvasTexture(c),depthTest:false,transparent:true,fog:false}));s.scale.set(2.2,.55,1);s.renderOrder=10;return s;
}

// ===== palco 3D (lobby e personalização) =====
var stg={},stgMode='';
function stageClear(){for(var k in stg)scene.remove(stg[k].root);stg={};}
function stageRebuild(){
  stageClear();if(!stgMode)return;
  var list=[];
  if(stgMode==='custom')list.push({id:'me',n:cleanName(nameEl.value),sk:mySkv});
  else for(var id in mp.players)list.push({id:id,n:mp.players[id].n+(id==='H'?' 👑':''),sk:mp.players[id].sk});
  var n=list.length,sp=n>5?1.1:1.4,sy=gh(0,8);
  list.forEach(function(p,i){
    var A=mkPAv(skToC(p.sk),p.sk),root=new THREE.Group();A.gn.visible=false;A.aim.rotation.x=-1.25;root.add(A.av);
    var tag=mkTag(p.n);tag.position.y=2.3;root.add(tag);root.position.set((i-(n-1)/2)*sp,sy,8);scene.add(root);stg[p.id]={root:root,A:A,i:i};
  });
}
function stageSet(m){stgMode=m;mpEl.classList.toggle('cu',!!m);stageRebuild();}
function show(p){panels.forEach(function(n){$('mp-'+n).hidden=(n!==p);});wardOn=(p==='ward');if(inMenu)stageSet(p==='lobby'?'lobby':(p==='custom'||p==='ward')?'custom':'');}

// ===== painel de personagem =====
(function(){
  var CP=document.createElement('div');CP.className='mpbox';CP.id='mp-custom';CP.hidden=true;mpEl.appendChild(CP);
  function sw(k,arr){return '<div class="swr">'+arr.map(function(c,i){return '<button class="sw" data-k="'+k+'" data-v="'+i+'" style="background:#'+('000000'+c.toString(16)).slice(-6)+'"></button>';}).join('')+'</div>';}
  function op(k,arr){return '<div class="swr">'+arr.map(function(c,i){return '<button class="op" data-k="'+k+'" data-v="'+i+'">'+c+'</button>';}).join('')+'</div>';}
  CP.innerHTML='<div class="mptitle sm">🎨 Personagem</div><div class="swr" id="cu-pre">'+PRESETS.map(function(p,i){return '<button class="op" data-p="'+i+'">'+p.n+'</button>';}).join('')+'</div>'+
    '<label>Camisa</label>'+sw('sh',SHIRT)+'<label>Calça</label>'+sw('pa',PANTS)+'<label>Pele</label>'+sw('sk',SKINS)+'<label>Chapéu</label>'+op('ha',HATS)+'<label>Rosto</label>'+op('ac',ACCS)+
    '<label>Cor do acessório</label>'+sw('hc',ACCC)+'<label>Mochila</label>'+op('bp',['Não','Sim'])+'<button class="mbtn pri" id="b-cu-ok">✔ Pronto</button>';
  function mark(){[].forEach.call(CP.querySelectorAll('[data-k]'),function(b){b.classList.toggle('on',mySkv[b.dataset.k]===+b.dataset.v);});}
  CP.addEventListener('click',function(e){
    var b=e.target.closest('button');if(!b)return;
    if(b.dataset.p!=null)mySkv=cleanSk(PRESETS[+b.dataset.p].s);else if(b.dataset.k){mySkv[b.dataset.k]=+b.dataset.v;}else return;
    saveSk();mark();stageRebuild();
  });
  $('b-cu-ok').onclick=function(){show('home');};
  $('b-custom').onclick=function(){mark();show('custom');};
})();

// ===== catálogo de roupas (lobby) =====
var wardF='body',wardOn=false,wardC=[3.7,1.55,14.8,3.7,1.0,8],WF={body:[3.7,1.55,14.8,3.7,1.0,8],head:[1.35,1.72,11.2,1.35,1.66,8],feet:[1.9,.8,11.8,1.9,.5,8]};
(function(){
  var W=$('mp-ward');if(!W)return;
  var CATS=[['pre','✨ Visuais'],['hair','💇 Cabelo'],['hat','🧢 Chapéu'],['mask','😷 Máscara'],['glasses','🕶️ Óculos'],['neck','📿 Colar'],['torso','👕 Cima'],['legs','👖 Calça'],['shoes','👟 Tênis'],['watch','⌚ Relógio']];
  var FOC={pre:'body',hair:'head',hat:'head',mask:'head',glasses:'head',neck:'head',torso:'body',legs:'body',shoes:'feet',watch:'body'};
  var NONE={hair:'Cabelo original',torso:'Regata do CJ',legs:'Jeans do CJ',shoes:'Tênis do CJ'};
  var TC=['#17181b','#ececec','#85888d','#b3201f','#e0742a','#d8b629','#2f6b3a','#2c55a8','#6b3f93','#d96aa0','#6b4428','#c9b48a'];
  var cat='pre';
  W.innerHTML='<div class="mptitle sm">👕 Roupas</div><div class="wtabs" id="w-tabs"></div><div class="wgrid" id="w-grid"></div><div id="w-extra"></div>'+
    '<label>Pele</label><div class="swr" id="w-skin"></div><div class="row2"><button class="mbtn sm" id="w-rnd">🎲 Aleatório</button><button class="mbtn sm" id="w-clr">↺ CJ original</button></div><button class="mbtn pri" id="b-ward-ok">✔ Pronto</button>';
  function O(){var q=window.OFX?OFX.clean(mySkv.o):null;if(!q)q={st:{},tn:{},sk:1,hc:0};mySkv.o=q;return q;}
  function hexOf(c){return '#'+('000000'+c.toString(16)).slice(-6);}
  function nice(id){return id.charAt(0).toUpperCase()+id.slice(1);}
  function redress(){
    saveSk();wardF=FOC[cat]||'body';
    var e=stg.me;if(e&&e.A&&e.A.bm&&window.CJ&&CJ.dress)CJ.dress(e.A,mySkv.o);else stageRebuild();
  }
  function draw(){
    var o=O(),i,h='';
    $('w-tabs').innerHTML=CATS.map(function(c){return '<button class="wtab'+(c[0]===cat?' on':'')+'" data-c="'+c[0]+'">'+c[1]+'</button>';}).join('');
    if(!window.OFX||!OFX.ready){$('w-grid').innerHTML='<div class="mphint" style="grid-column:1/3">'+(window.OFX&&typeof DecompressionStream!=='undefined'?'Carregando catálogo…':'Catálogo indisponível neste navegador.')+'</div>';$('w-extra').innerHTML='';}
    else if(cat==='pre'){
      h='<button class="wit'+(!OFX.any(o)?' on':'')+'" data-p="-1"><i class="wdot" style="background:#ececec"></i><span>CJ original<small>Visual padrão</small></span></button>';
      OFX.PRESETS.forEach(function(p,i){
        var dots=['torso','legs','shoes'].map(function(s){var id=p.o.st[s];var it=id&&OFX.LIST[s].filter(function(x){return x.id===id;})[0];var c=p.o.tn[s]||(it&&it.k)||'#888';return '<i class="wdot" style="background:'+c+'"></i>';}).join('');
        h+='<button class="wit" data-p="'+i+'"><span class="wd3">'+dots+'</span><span>'+p.n+'<small>'+p.d+'</small></span></button>';});
      $('w-grid').innerHTML=h;$('w-extra').innerHTML='';
    }else{
      var cur=o.st[cat]||'';
      h='<button class="wit'+(!cur?' on':'')+'" data-id=""><i class="wdot" style="background:transparent"></i><span>'+(NONE[cat]||'Nenhum')+'</span></button>';
      OFX.LIST[cat].forEach(function(it){h+='<button class="wit'+(it.id===cur?' on':'')+'" data-id="'+it.id+'"><i class="wdot" style="background:'+it.k+'"></i><span>'+nice(it.id)+'</span></button>';});
      $('w-grid').innerHTML=h;
      var ex='';
      if(cat==='hair'){ex='<label>Cor do cabelo</label><div class="swr">'+OFX.HCOL.map(function(c,i){return '<button class="sw'+(o.hc===i?' on':'')+'" data-hc="'+i+'" style="background:'+c+'"></button>';}).join('')+'</div>';}
      else if(cur&&cat!=='neck'&&cat!=='watch'&&cat!=='glasses'){ex='<label>Cor</label><div class="swr"><button class="op'+(!o.tn[cat]?' on':'')+'" data-tc="">Original</button>'+TC.map(function(c){return '<button class="sw'+(o.tn[cat]===c?' on':'')+'" data-tc="'+c+'" style="background:'+c+'"></button>';}).join('')+'</div>';}
      $('w-extra').innerHTML=ex;
    }
    $('w-skin').innerHTML=(window.OFX?OFX.TONES:[]).map(function(c,i){return '<button class="sw'+(o.sk===i?' on':'')+'" data-sk="'+i+'" style="background:'+c+'"></button>';}).join('');
  }
  W.addEventListener('click',function(e){
    var b=e.target.closest('button');if(!b||!window.OFX)return;var o=O(),d=b.dataset;
    if(d.c!=null){cat=d.c;wardF=FOC[cat]||'body';draw();var g=$('w-grid');if(g)g.scrollTop=0;return;}
    if(d.p!=null){var k=+d.p;mySkv.o=k<0?{st:{},tn:{},sk:o.sk,hc:0}:OFX.clean({st:OFX.PRESETS[k].o.st,tn:OFX.PRESETS[k].o.tn,sk:o.sk,hc:o.hc});}
    else if(d.id!=null){if(d.id){o.st[cat]=d.id;delete o.tn[cat];}else{delete o.st[cat];delete o.tn[cat];}mySkv.o=o;}
    else if(d.tc!=null){if(d.tc)o.tn[cat]=d.tc;else delete o.tn[cat];mySkv.o=o;}
    else if(d.hc!=null){o.hc=+d.hc;mySkv.o=o;}
    else if(d.sk!=null){o.sk=+d.sk;mySkv.o=o;}
    else return;
    mySkv.o=OFX.clean(mySkv.o);redress();draw();
  });
  $('w-rnd').onclick=function(){if(!window.OFX||!OFX.ready)return;var o=O(),r=OFX.random();r.sk=o.sk;mySkv.o=r;redress();draw();};
  $('w-clr').onclick=function(){var o=O();mySkv.o={st:{},tn:{},sk:o.sk,hc:0};redress();draw();};
  $('b-ward-ok').onclick=function(){saveSk();show('home');};
  $('b-custom').onclick=function(){cat='pre';wardF='body';draw();show('ward');};
  if(window.OFX)OFX.onReady(function(){if(!W.hidden)draw();});
})();

// ===== sombras / céu / menu =====
function flagShadows(root){
  (function walk(o){
    if(o===cam)return;
    if(o.isMesh&&!o.userData.sh){o.userData.sh=1;var m=o.material;
      if(m&&!Array.isArray(m)&&!m.isMeshBasicMaterial&&!m.transparent){if(o.geometry===gg)o.receiveShadow=true;else{o.castShadow=true;o.receiveShadow=true;}}}
    for(var i=0;i<o.children.length;i++)walk(o.children[i]);
  })(root);
}
MPX.shadowQ=function(){
  var lvl=ST.sh>=0?ST.sh:gq,on=lvl>0,prev=R.shadowMap.enabled;
  R.shadowMap.enabled=on;sun.castShadow=on;
  var sz=lvl>=2?2048:1024;
  if(sun.shadow.mapSize.x!==sz){sun.shadow.mapSize.set(sz,sz);if(sun.shadow.map){sun.shadow.map.dispose();sun.shadow.map=null;}}
  if(prev!==on)scene.traverse(function(o){if(o.material){(Array.isArray(o.material)?o.material:[o.material]).forEach(function(m){m.needsUpdate=true;});}});
};
MPX.sky=function(){
  skyD.position.copy(cam.position);
  var sx=Math.round(P.x/2)*2,sz=Math.round(P.z/2)*2,sy=Math.round(P.gy);
  if(inMenu){sx=0;sz=8;sy=0;}
  sun.target.position.set(sx,sy,sz);sun.position.set(sx+SUNO.x,sy+SUNO.y,sz+SUNO.z);
};
var lastFov=0;
MPX.menuFrame=function(dt,t){uncull();sTick();
  var f=stgMode?60:72;if(f!==lastFov){cam.fov=f;cam.updateProjectionMatrix();lastFov=f;}
  if(stgMode){
    var sy=gh(0,8),wf=(wardOn&&WF[wardF])||WF.body,wq,wk=Math.min(1,dt*6),wsw=(wardOn&&wardF!=='body')?.35:1;
    for(wq=0;wq<6;wq++)wardC[wq]+=(wf[wq]-wardC[wq])*wk;
    cam.position.set(wardC[0]+Math.sin(t*.3)*.4*wsw,sy+wardC[1],wardC[2]);cam.lookAt(wardC[3],sy+wardC[4],wardC[5]);
    for(var k in stg){var s=stg[k];s.A.av.rotation.y=Math.PI+(stgMode==='custom'?Math.sin(t*.7)*(wsw<1?.7:1.3):Math.sin(t*.8+s.i)*.3);s.A.body.position.y=Math.sin(t*2+s.i)*.012;if(s.A.cj)s.A.cj.upd(dt,{raw:1,hold:false});}
  }else{var a=t*.08,r=34,x=Math.sin(a)*r,z=Math.cos(a)*r;cam.position.set(x,gh(x,z)+9,z);cam.lookAt(0,2,0);}
  MPX.sky();R.render(scene,cam);
};

// ===== terceira pessoa =====
var tps=true,selfA=null,selfKey='',camAct=false,gv=true,svP=new THREE.Vector3(),svQ=new THREE.Quaternion(),sLast=0,sPx=0,sPz=0,sPh=0,sSm=0,sFall=0,fwdV=new THREE.Vector3(),tgtV=new THREE.Vector3();
MPX.tps=function(){tps=!tps;toast(tps?'📷 Câmera: 3ª pessoa':'📷 Câmera: 1ª pessoa');if(!tps&&selfA)selfA.root.visible=false;};
var tpC=new THREE.Vector3(),tpRay=new THREE.Vector3();
function tpPose(o){ // câmera por cima do ombro direito; de perto ao mirar
  var a=Math.max(0,Math.min(1,ads)),D=1.95-.75*a+(spr?.4:0),S=.66+.2*a,U=.26-.1*a;
  var ex=cam.position.x,ey=cam.position.y,ez=cam.position.z;
  fwdV.set(0,0,-1).applyQuaternion(cam.quaternion);
  var rx=Math.cos(P.yaw),rz=-Math.sin(P.yaw);
  var cx=ex+rx*S-fwdV.x*D,cy=ey+U-fwdV.y*D,cz=ez+rz*S-fwdV.z*D,k=1;
  for(var s2=1;s2<=12;s2++){var f=s2/12,px=ex+(cx-ex)*f,py2=ey+(cy-ey)*f,pz=ez+(cz-ez)*f;tmpV.set(px,py2,pz);
    if(py2<gh(px,pz)+.3){k=(s2-1)/12;break;}
    var L=gl(px,pz),hit=false;for(var c=0;c<L.length;c++)if(hitK(L[c],tmpV)){hit=true;break;}
    if(hit){k=(s2-1)/12;break;}}
  o.set(ex+(cx-ex)*k,ey+(cy-ey)*k,ez+(cz-ez)*k);
  return k;
}
MPX.aimE=false;
MPX.tpsOn=function(){return tps&&vm==='foot'&&!scoped&&!inMenu;};
// ponto que a mira (centro da tela) está apontando; o tiro sai do cano e converge nele
MPX.aim=function(muz,tgt,assist){
  if(!MPX.tpsOn()||!selfA||!selfA.root.visible)return false;
  var W=WP[cw],i,c,en,L,h,x,y,z;
  selfA.A.gn.localToWorld(muz.set(0,.02,W.mz||-.6));
  tpPose(tpC);
  var t0=(cam.position.x-tpC.x)*fwdV.x+(cam.position.y-tpC.y)*fwdV.y+(cam.position.z-tpC.z)*fwdV.z;if(t0<0)t0=0;
  var tt=90,hitE=null;
  for(var t=t0+.4;t<90;t+=.5){
    x=tpC.x+fwdV.x*t;y=tpC.y+fwdV.y*t;z=tpC.z+fwdV.z*t;tpRay.set(x,y,z);
    if(y<=gh(x,z)+.03){tt=t;break;}
    L=gl(x,z);h=false;for(c=0;c<L.length;c++)if(hitK(L[c],tpRay)){h=true;break;}
    if(!h)for(i=0;i<cars.length;i++)if(inCar(cars[i],tpRay)){h=true;break;}
    if(!h)for(i=0;i<enemies.length;i++){en=enemies[i];if(en.dead)continue;var eg=gh(en.x,en.z);if(Math.hypot(x-en.x,z-en.z)<.6&&y>eg&&y<eg+2.05){hitE=en;h=true;break;}}
    if(h){tt=t;break;}
  }
  tgt.set(tpC.x+fwdV.x*tt,tpC.y+fwdV.y*tt,tpC.z+fwdV.z*tt);
  if(assist){ // ajuda de mira: puxa levemente para o peito do inimigo mais próximo da mira
    var best=null,bd=1.1;
    for(i=0;i<enemies.length;i++){en=enemies[i];if(en.dead)continue;
      var cx=en.x,cy=gh(en.x,en.z)+(en.cr>.5?.8:1.25),cz=en.z,vx=cx-tpC.x,vy=cy-tpC.y,vz=cz-tpC.z,al=vx*fwdV.x+vy*fwdV.y+vz*fwdV.z;
      if(al<t0||al>Math.min(tt+1.5,70))continue;
      var qx=vx-fwdV.x*al,qy=vy-fwdV.y*al,qz=vz-fwdV.z*al,pd=Math.hypot(qx,qy,qz);
      if(pd<bd&&los(muz.x,muz.z,cx,cz,muz.y,cy)){bd=pd;best=[cx,cy,cz];}
    }
    if(best){var m=ads>.5?.85:.5;tgt.x+=(best[0]-tgt.x)*m;tgt.y+=(best[1]-tgt.y)*m;tgt.z+=(best[2]-tgt.z)*m;hitE=hitE||true;}
  }
  MPX.aimE=!!hitE;
  return true;
};
MPX.cam=function(on){
  if(on){
    if(P.dead&&zm.on&&mp.active){var SL=specList();if(SL.length){var tg=SL[specI%SL.length];camAct=true;svP.copy(cam.position);svQ.copy(cam.quaternion);gv=gun.visible;gun.visible=false;var fx2=-Math.sin(tg.yaw),fz2=-Math.cos(tg.yaw);cam.position.set(tg.x-fx2*3.6,tg.y+2.3,tg.z-fz2*3.6);cam.lookAt(tg.x,tg.y+1.3,tg.z);if(selfA)selfA.root.visible=false;return;}}
    if(!tps||vm!=='foot'||inMenu||scoped){camAct=false;if(selfA)selfA.root.visible=false;return;}
    camAct=true;svP.copy(cam.position);svQ.copy(cam.quaternion);gv=gun.visible;gun.visible=false;
    var k=tpPose(tpC);cam.position.copy(tpC);
    var key=JSON.stringify(mySkv);
    if(!selfA||selfKey!==key){if(selfA)scene.remove(selfA.root);var A0=mkPAv(skToC(mySkv),mySkv),r0=new THREE.Group();r0.add(A0.av);scene.add(r0);
      var fg=new THREE.Group();[0,Math.PI/4].forEach(function(rz){var pl=new THREE.Mesh(new THREE.PlaneGeometry(.3,.3),fm);pl.rotation.z=rz;fg.add(pl);});var pl3=new THREE.Mesh(new THREE.PlaneGeometry(.4,.14),fm);pl3.rotation.y=Math.PI/2;pl3.position.z=-.1;fg.add(pl3);fg.visible=false;A0.fl=fg;
      selfA={A:A0,root:r0,cw:'',fy:P.yaw,ak:0};selfKey=key;}
    var A=selfA.A;
    if(selfA.cw!==cw){selfA.cw=cw;while(A.gn.children.length)A.gn.remove(A.gn.children[0]);
      var src=gm[cw];if(src){var cl2=src.clone();cl2.visible=true;A.gn.add(cl2);}
      var Wc=WP[cw];A.gn.position.set(0,-.04,(!Wc.mel&&Wc.mz>-.5)?-.55:-.45);A.fl.position.set(0,.02,Wc.mz||-.6);A.gn.add(A.fl);}
    var now=performance.now(),dt=Math.min(.1,Math.max(.001,(now-sLast)/1000));sLast=now;
    var dxp=P.x-sPx,dzp=P.z-sPz,sp=Math.hypot(dxp,dzp)/dt;sPx=P.x;sPz=P.z;sSm+=(sp-sSm)*Math.min(1,dt*8);sPh+=dt*Math.min(sSm,9)*1.5;
    var sw=Math.sin(sPh)*Math.min(1,sSm/3)*.9;A.lL.rotation.x=sw;A.lR.rotation.x=-sw;A.body.scale.y=crouch?.75:1;
    var Wn=WP[cw],recent=(now-lastShotMs)<1500,aimM=!P.dead&&(ads>.25||recent||swT>0||punchT>0||pushT>0);
    selfA.ak+=((aimM?1:0)-selfA.ak)*Math.min(1,dt*10);
    if(Wn.mel)A.aim.rotation.x=-.3-(swT>0?Math.sin((1-Math.max(0,swT)/.28)*Math.PI)*1.3:0);
    else A.aim.rotation.x=P.pitch*selfA.ak-.55*(1-selfA.ak);
    A.fl.visible=flashT>0&&!Wn.mel;
    var ty=selfA.fy;if(aimM||P.dead)ty=P.yaw;else if(sSm>1.2)ty=Math.atan2(-dxp,-dzp);
    selfA.fy+=adiff(selfA.fy,ty)*Math.min(1,dt*(aimM?16:9));
    sFall+=((P.dead?1:0)-sFall)*Math.min(1,dt*6);A.av.rotation.x=-1.5*sFall;A.av.position.y=.2*sFall;A.av.rotation.y=selfA.fy;
    selfA.root.position.set(P.x,P.gy+py,P.z);selfA.root.visible=k>.25;
    if(A.cj)A.cj.upd(dt,{yaw:P.yaw,look:P.pitch,aimOn:aimM,hold:true,crouch:crouch,dead:P.dead,air:py>.05,mz:Wn.mz,mel:Wn.mel,rl:rl>0?1-rl/AM[cw].rt:-1,swing:(Wn.mel&&swT>0)?1-Math.max(0,swT)/.28:-1,pn:punchT>0?1-punchT/PUNCH_DUR:-1,ph:punchHand,ps:pushT>0?1-pushT/PUSH_DUR:-1});
  }else if(camAct){cam.position.copy(svP);cam.quaternion.copy(svQ);gun.visible=gv;camAct=false;}
};

// ===== avatares remotos =====
function mkRemote(id){
  if(id===mp.myId)return null;
  var pl=mp.players[id],A=mkPAv(skToC(pl&&pl.sk),pl&&pl.sk),root=new THREE.Group();
  root.add(A.av);var nm=pl?pl.n:'Jogador',tag=mkTag(nm);tag.position.y=2.3;root.add(tag);scene.add(root);
  var rp={id:id,A:A,root:root,tag:tag,nm:nm,init:0,x:0,y:0,z:0,yaw:0,pitch:0,tx:0,ty:0,tz:0,tyaw:0,tp:0,w:'ak',c:0,car:0,dead:false,fall:0,ph:0,sm:0,px:0,pz:0,cx:0,cy:0,cz:0,cyaw:0,cxT:0,cyT:0,czT:0,cyawT:0,cinit:0,cp:null};
  mp.rp[id]=rp;return rp;
}
function rmRemote(id){var rp=mp.rp[id];if(!rp)return;scene.remove(rp.root);if(rp.cp)scene.remove(rp.cp);delete mp.rp[id];}
function pruneRemotes(){for(var id in mp.rp){if(!mp.players[id])rmRemote(id);else if(mp.players[id].n!==mp.rp[id].nm){var rp=mp.rp[id];rp.root.remove(rp.tag);rp.nm=mp.players[id].n;rp.tag=mkTag(rp.nm);rp.tag.position.y=2.3;rp.root.add(rp.tag);}}}
function remoteState(m){
  if(m.id===mp.myId)return;
  var rp=mp.rp[m.id]||mkRemote(m.id);if(!rp)return;
  rp.tx=m.x;rp.ty=m.y;rp.tz=m.z;rp.tyaw=m.yw;rp.tp=m.pt;rp.w=m.w;rp.pn=(m.pn>=0)?m.pn:-1;rp.ps=(m.ps>=0)?m.ps:-1;rp.ph=m.ph|0;rp.c=m.c;rp.car=m.dr;rp.dead=!!m.d;
  rp.cxT=m.cx;rp.czT=m.cz;rp.cyT=m.cy;rp.cyawT=m.cr;rp.cinit=1;
}
function updRemote(rp,dt){
  var k=1-Math.exp(-dt*14),A=rp.A;
  if(!rp.init||Math.abs(rp.tx-rp.x)+Math.abs(rp.tz-rp.z)>25){rp.x=rp.tx;rp.y=rp.ty;rp.z=rp.tz;rp.yaw=rp.tyaw;rp.pitch=rp.tp;rp.cx=rp.cxT;rp.cy=rp.cyT;rp.cz=rp.czT;rp.cyaw=rp.cyawT;rp.px=rp.x;rp.pz=rp.z;rp.init=1;}
  rp.x+=(rp.tx-rp.x)*k;rp.y+=(rp.ty-rp.y)*k;rp.z+=(rp.tz-rp.z)*k;rp.yaw+=adiff(rp.yaw,rp.tyaw)*k;rp.pitch+=(rp.tp-rp.pitch)*k;
  rp.cx+=(rp.cxT-rp.cx)*k;rp.cy+=(rp.cyT-rp.cy)*k;rp.cz+=(rp.czT-rp.cz)*k;rp.cyaw+=adiff(rp.cyaw,rp.cyawT)*k;
  var sp=Math.hypot(rp.x-rp.px,rp.z-rp.pz)/Math.max(dt,.001);rp.px=rp.x;rp.pz=rp.z;rp.sm+=(sp-rp.sm)*Math.min(1,dt*8);
  rp.ph+=dt*Math.min(rp.sm,9)*1.5;var sw=Math.sin(rp.ph)*Math.min(1,rp.sm/3)*.9;
  A.lL.rotation.x=sw;A.lR.rotation.x=-sw;A.body.scale.y=rp.c?.75:1;A.aim.rotation.x=rp.pitch;
  var L=(wL[rp.w]||.7)*.9;A.gn.scale.z=L/.6;A.gn.position.z=-(.15+L/2);
  rp.fall+=((rp.dead?1:0)-rp.fall)*Math.min(1,dt*6);A.av.rotation.x=-1.5*rp.fall;A.av.position.y=.2*rp.fall;A.av.rotation.y=rp.yaw;
  A.av.visible=!rp.car;rp.root.position.set(rp.x,rp.y,rp.z);
  if(A.cj){var wr=WP[rp.w]||WP.ak;A.cj.upd(dt,{yaw:rp.yaw,look:rp.pitch,aimOn:true,hold:true,crouch:!!rp.c,dead:rp.dead,air:(rp.y-floorH(rp.x,rp.z,rp.y))>.25,mz:wr.mz,mel:wr.mel,rl:-1,swing:-1,pn:(rp.pn>=0?rp.pn:-1),ps:(rp.ps>=0?rp.ps:-1),ph:rp.ph|0});}
  rp.tag.visible=!rp.dead&&Math.hypot(rp.x-cam.position.x,rp.z-cam.position.z)<80;
  var showCar=!!myCar&&!zm.on&&(rp.car||(rp.cinit&&Math.hypot(rp.cx-myCar.x,rp.cz-myCar.z)>4));
  if(showCar&&!rp.cp){var dv0=myCar.drv,dvv=dv0&&dv0.visible;if(dv0)dv0.visible=false;rp.cp=myCar.g.clone(true);if(dv0)dv0.visible=dvv;scene.add(rp.cp);}
  if(rp.cp){rp.cp.visible=showCar;rp.cp.position.set(rp.cx,rp.cy,rp.cz);rp.cp.rotation.set(0,rp.cyaw,0,'YXZ');}
}
function remoteFire(m){
  var W=WP[m.w]||WP.ak,n=W.pel>1?4:1;
  for(var i=0;i<n;i++){
    var s=n>1?W.spr*1.5:0,d=new THREE.Vector3(m.d[0]+(Math.random()-.5)*s,m.d[1]+(Math.random()-.5)*s,m.d[2]+(Math.random()-.5)*s).normalize();
    var me=new THREE.Mesh(bGeo,bM);me.position.set(m.o[0],m.o[1],m.o[2]);me.lookAt(me.position.clone().add(d));scene.add(me);rbul.push({m:me,v:d.multiplyScalar(110),l:.9});
  }
  var dd=Math.hypot(m.o[0]-cam.position.x,m.o[2]-cam.position.z);if(dd<90)sfx(Math.max(.08,1-dd/90));
}
function stepRb(dt){
  for(var i=rbul.length-1;i>=0;i--){
    var b=rbul[i],p=b.m.position;b.l-=dt;p.x+=b.v.x*dt;p.y+=b.v.y*dt;p.z+=b.v.z*dt;
    var dead=b.l<=0||p.y<=gh(p.x,p.z)+.03;
    if(!dead){var L=gl(p.x,p.z);for(var c=0;c<L.length;c++)if(hitK(L[c],p)){dead=true;break;}}
    if(dead){scene.remove(b.m);rbul.splice(i,1);}
  }
}

// ===== ZUMBIS =====
var zm={on:false,l:{},nid:1,wave:0,toSpawn:0,spT:0,wvT:0,sendT:0,allDead:0,left:0,ut:0};
var ZT={
 w:{hp:3,sp:3.3,wsp:1,dm:5,cd:1.1,wu:.38,sc:1,sight:18,fov:1.3,hh:1.85,mdl:['01','03','04','09','11','12','13','17','22','19','14'],nm:'COMUM'},
 r:{hp:5,sp:5.4,wsp:1.8,dm:8,cd:.7,wu:.26,sc:.95,sight:30,fov:1.6,hh:1.5,mdl:['17','22','04'],nm:'HUNTER',col:0x3d8bff,tint:0xb5cbff},
 b:{hp:40,sp:4.4,wsp:1.5,dm:24,cd:1.8,wu:.6,sc:1.5,sight:55,fov:3.14,hh:1.85,mdl:['16','20','12'],nm:'TANK',col:0xff3b30,tint:0xffa090},
 x:{hp:3,sp:2.1,wsp:.9,dm:4,cd:1.2,wu:.4,sc:1.05,sight:22,fov:1.3,hh:1.85,mdl:['14','13'],nm:'BOOMER',col:0xe6e04a,tint:0xd6e68a},
 c:{hp:2,sp:4.6,wsp:1.2,dm:6,cd:.9,wu:.35,sc:1,sight:20,fov:1.5,hh:.8,mdl:['10'],nm:'CRAWLER',col:0xc77dff,tint:0xe0cfff},
 s:{hp:4,sp:3.6,wsp:1,dm:5,cd:1.2,wu:.38,sc:1,sight:35,fov:2.2,hh:1.85,mdl:['01','05'],nm:'SCREAMER',col:0xff7ad9,tint:0xffc8ee}
};
// ===== modelos/animações Source (Zombie Viewer) → THREE.SkinnedMesh + AnimationMixer =====
var ZV={mdl:{},clip:{},tex:{},bk:null,TS:.0115,Q:null};
function zb64(id){var e=document.getElementById(id);if(!e)return null;var s=atob(e.textContent.trim()),n=s.length,u=new Uint8Array(n);for(var i=0;i<n;i++)u[i]=s.charCodeAt(i);return u;}
function zKey(n){return n.replace(/^valvebiped\./i,'').toLowerCase().replace(/[^a-z0-9]/g,'').replace(/toe0$/,'toe');}
function zHdr(u){var hl=new DataView(u.buffer).getUint32(0,true);return{h:JSON.parse(new TextDecoder().decode(u.subarray(4,4+hl))),o:4+hl};}
function zTex(n){
  if(ZV.tex[n])return ZV.tex[n];var e=document.getElementById('zt:'+n),im=new Image(),t=new THREE.Texture(im);
  t.wrapS=t.wrapT=THREE.RepeatWrapping;im.onload=function(){t.needsUpdate=true;};if(e)im.src='data:image/jpeg;base64,'+e.textContent.trim();
  return ZV.tex[n]=t;
}
function zBones(M,par){
  var bs=[],i;for(i=0;i<M.nb;i++){var b=new THREE.Bone();b.name=M.bn[i];b.position.set(M.rest[i*6],M.rest[i*6+1],M.rest[i*6+2]);
    b.quaternion.setFromEuler(new THREE.Euler(M.rest[i*6+3],M.rest[i*6+4],M.rest[i*6+5],'ZYX'));bs.push(b);(M.par[i]<0?par:bs[M.par[i]]).add(b);}
  return bs;
}
function zModel(id){
  if(ZV.mdl[id])return ZV.mdl[id];var u=zb64('zm:'+id);if(!u)return null;
  var H=zHdr(u),h=H.h,o=H.o,nV=h.nV,nI=h.nI,i,B=u.buffer;
  var pos=new Float32Array(B.slice(o,o+nV*12));o+=nV*12;var uv=new Float32Array(B.slice(o,o+nV*8));o+=nV*8;
  var n8=new Int8Array(B,o,nV*4);o+=nV*4;var si=new Uint8Array(B,o,nV*4);o+=nV*4;var sw8=new Uint8Array(B,o,nV*4);o+=nV*4;
  var idx=new Uint16Array(B.slice(o,o+nI*2)),nor=new Float32Array(nV*3),sw=new Float32Array(nV*4),si16=new Uint16Array(nV*4);
  for(i=0;i<nV;i++){var x=n8[i*4],y=n8[i*4+1],z=n8[i*4+2],l=Math.sqrt(x*x+y*y+z*z)||1;nor[i*3]=x/l;nor[i*3+1]=y/l;nor[i*3+2]=z/l;}
  for(i=0;i<nV*4;i++){sw[i]=sw8[i]/255;si16[i]=si[i];}
  var g=new THREE.BufferGeometry();
  g.setAttribute('position',new THREE.BufferAttribute(pos,3));g.setAttribute('normal',new THREE.BufferAttribute(nor,3));g.setAttribute('uv',new THREE.BufferAttribute(uv,2));
  g.setAttribute('skinIndex',new THREE.BufferAttribute(si16,4));g.setAttribute('skinWeight',new THREE.BufferAttribute(sw,4));g.setIndex(new THREE.BufferAttribute(idx,1));
  h.groups.forEach(function(q,k){g.addGroup(q.start,q.count,k);});
  var M={geo:g,groups:h.groups,nb:h.bones.length,bn:h.bones.map(function(b){return zKey(b.n);}),par:h.bones.map(function(b){return b.p;}),rest:h.rest,mats:{}};
  if(!ZV.bk){ZV.bk={};M.bn.forEach(function(n){ZV.bk[n]=1;});ZV.Q=new THREE.Quaternion().multiplyQuaternions(new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0,1,0),Math.PI),new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(1,0,0),-Math.PI/2));}
  var tmp=new THREE.Group(),tb=zBones(M,tmp);tmp.updateMatrixWorld(true);M.inv=tb.map(function(b){return new THREE.Matrix4().copy(b.matrixWorld).invert();});
  return ZV.mdl[id]=M;
}
function zMats(M,tint){
  var k=tint||0;if(M.mats[k])return M.mats[k];
  return M.mats[k]=M.groups.map(function(q){return new THREE.MeshLambertMaterial({map:zTex(q.tex),skinning:true,color:tint||0xffffff,side:THREE.DoubleSide});});
}
var ZLOOP=/(Idle|Bored|Eating|WalkF|RunF|CrawlF|Loop)$/;
function zClip(name){
  if(ZV.clip[name]!==undefined)return ZV.clip[name];var u=zb64('za:'+name);if(!u)return ZV.clip[name]=null;
  var H=zHdr(u),h=H.h,nb=h.nodes.length,n=h.n,loop=ZLOOP.test(name),m=n+(loop?1:0),eul=new Float32Array(u.buffer.slice(H.o,H.o+n*nb*24)),tr=[],times=new Float32Array(m),f,i,e=new THREE.Euler(0,0,0,'ZYX'),qq=new THREE.Quaternion();
  for(f=0;f<m;f++)times[f]=f/30;
  for(i=0;i<nb;i++){
    var k=zKey(h.nodes[i]);if(!ZV.bk[k])continue;
    var q=new Float32Array(m*4),p=new Float32Array(m*3),mv=h.par[i]<0,j;
    for(f=0;f<m;f++){var o=((f%n)*nb+i)*6;e.set(eul[o+3],eul[o+4],eul[o+5],'ZYX');qq.setFromEuler(e);
      if(f>0&&qq.x*q[f*4-4]+qq.y*q[f*4-3]+qq.z*q[f*4-2]+qq.w*q[f*4-1]<0){qq.x=-qq.x;qq.y=-qq.y;qq.z=-qq.z;qq.w=-qq.w;}
      q[f*4]=qq.x;q[f*4+1]=qq.y;q[f*4+2]=qq.z;q[f*4+3]=qq.w;p[f*3]=eul[o];p[f*3+1]=eul[o+1];p[f*3+2]=eul[o+2];}
    for(j=3;j<p.length&&!mv;j++)if(Math.abs(p[j]-p[j%3])>.01)mv=true;
    tr.push(new THREE.QuaternionKeyframeTrack(k+'.quaternion',times,q));if(mv)tr.push(new THREE.VectorKeyframeTrack(k+'.position',times,p));
  }
  return ZV.clip[name]=new THREE.AnimationClip(name,(m-1)/30,tr);
}
// estado → animação (cada tipo usa seu conjunto: ZombieStandard / Scuttler / MeleeHeavy / Crawl / Vomiter / Screamer / Burster)
var ZAT={w:['AttackLeftA','AttackLeftB','AttackLeftC','AttackRightA','AttackRightB','AttackRightC','AttackTwoHand','AttackBite'],s:['AttackLeftA','AttackRightA','AttackTwoHand'],x:['AttackTwoHand','AttackLeftA'],
 b:['MeleeHeavy_AttackLeftA','MeleeHeavy_AttackRightA','MeleeHeavy_AttackTwoHand','MeleeHeavy_AttackBite'],r:['Scuttler_AttackTwoHand'],c:['CrawlAttackBite','CrawlAttackRight']};
function zPick(z,st,T){
  var t=z.t,Z='ZombieStandard_',sm=z.sm,id=z.id|0,a,o={};
  if(st===9){ // morte (tipos diferentes têm mortes próprias)
    if(t==='x')return['Burster_AttackBurst',{once:1,ts:1.5,f:.08}];
    if(t==='c')return[Z+'CrawlDeath'+(z.dk%2?'B':'F'),{once:1,f:.08}];
    return[(t==='r'&&z.dk<2?'Scuttler_Death':Z+'Death')+'FBLR'.charAt(z.dk&3),{once:1,f:.08}];
  }
  if(st===3){a=ZAT[t]||ZAT.w;a=a[(id+(z.sa|0)*3+(Math.random()*8|0))%a.length];if(a.indexOf('_')<0)a=Z+a;var c=zClip(a);return[a,{once:1,ts:c?Math.max(.8,Math.min(2.4,.55*c.duration/T.wu)):1,f:.07}];}
  if(st===4||st===11){var hd=st===11;return[t==='c'?Z+(hd?'CrawlHitHead':'CrawlHitFront'):t==='r'?'Scuttler_'+(hd?'HitHead':'HitFront'):t==='b'?'MeleeHeavy_'+(hd?'HitHead':'HitFront'):Z+(hd?'HitHead':'HitFront'),{once:1,ts:1.2,f:.05}];}
  if(st===5)return[Z+'Jump',{once:1,ts:1.45,f:.08}];
  if(st===7)return['Screamer_AttackScreamerIn',{once:1,ts:t==='s'?.8:1.3,f:.1}];
  if(st===10)return[Z+'RisingUp',{once:1,ts:1.15,f:.1}];
  if(st===12)return['Vomiter_AttackVomit',{once:1,ts:1.6,f:.1}];
  if(st===2||st===1||st===6){
    var w=st!==2;
    if(t==='c')return[Z+'CrawlF',{ts:Math.max(.6,sm/2.4)}];
    if(t==='r')return[w?'Scuttler_WalkF':'Scuttler_RunF',{ts:Math.max(.6,sm/(w?1.8:5))}];
    if(t==='b')return['MeleeHeavy_WalkF',{ts:Math.max(.6,sm/2.7)}];
    if(!w&&sm>2.6&&t!=='x')return[Z+'RunF',{ts:Math.max(.7,Math.min(1.6,sm/3.6))}];
    return[Z+'WalkF',{ts:Math.max(.6,Math.min(2,sm/(w?1.1:1.7)))}];
  }
  if(t==='c')return[Z+'CrawlIdle',{}];if(t==='r')return['Scuttler_StandIdle',{}];if(t==='b')return['MeleeHeavy_StandIdle',{}];
  return[id%7===0?Z+'Eating':(id%4===0?Z+'Bored':Z+'StandIdle'),{}];
}
function zPlay(z,name,o){
  var c=zClip(name);if(!c)return;var a=z.acts[name]||(z.acts[name]=z.mx.clipAction(c));
  if(z.cur===a){a.timeScale=o.ts||1;return;}
  a.reset();a.setLoop(o.once?THREE.LoopOnce:THREE.LoopRepeat,Infinity);a.clampWhenFinished=!!o.once;a.timeScale=o.ts||1;a.setEffectiveWeight(1);a.play();
  if(z.cur)z.cur.crossFadeTo(a,o.f===undefined?.18:o.f,false);z.cur=a;
}
function zMake(z){
  var T=ZT[z.t]||ZT.w,id=z.id|0,M=zModel(T.mdl[(id*7+(id>>2))%T.mdl.length]);
  z.root=new THREE.Group();z.sc=T.sc*(z.t==='w'?.94+((id*37)%11)/100:1);z.ps={};z.sm=0;z.sa=0;z.ls=-1;z.acts={};z.t0=Math.random()*20;
  if(M){
    var mod=new THREE.Group();mod.scale.setScalar(ZV.TS);mod.quaternion.copy(ZV.Q);
    var bs=zBones(M,mod),hq0=M.bn.findIndex(function(n){return n.indexOf('head')>=0;}),sk=new THREE.Skeleton(bs,M.inv),m=new THREE.SkinnedMesh(M.geo,zMats(M,T.tint));m.frustumCulled=false;mod.add(m);mod.updateMatrixWorld(true);m.bind(sk,new THREE.Matrix4());
    z.root.add(mod);z.mx=new THREE.AnimationMixer(mod);if(hq0>=0)z.hb=bs[hq0];
  }
  if(z.t!=='w'){ // anel no chão + rótulo (visível através de paredes) identificam o especial
    var ring=new THREE.Mesh(new THREE.RingGeometry(.7,.95,28),new THREE.MeshBasicMaterial({color:T.col,transparent:true,opacity:.6,depthWrite:false,side:THREE.DoubleSide}));
    ring.rotation.x=-Math.PI/2;ring.position.y=.06;z.root.add(ring);z.ring=ring;
    var tg=mkTag(T.nm);tg.position.y=z.t==='c'?1.2:(z.t==='b'?2.9:2.25);tg.scale.set(1.8,.45,1);z.root.add(tg);z.tag=tg;
  }
  scene.add(z.root);
}
// ===== VÔMITO do boomer: textura + jato saindo da boca =====
var VOM={tex:null,url:null,P:[],S:[],g:null,h:null};
function vomTex(){
  if(VOM.tex)return VOM.tex;
  var c=document.createElement('canvas');c.width=c.height=128;var x=c.getContext('2d'),i;
  var g=x.createRadialGradient(64,64,4,64,64,62);g.addColorStop(0,'rgba(222,226,96,1)');g.addColorStop(.55,'rgba(176,190,52,.95)');g.addColorStop(1,'rgba(120,140,30,0)');
  x.fillStyle=g;x.beginPath();x.arc(64,64,62,0,6.283);x.fill();
  for(i=0;i<46;i++){var a=Math.random()*6.283,r=Math.random()*46,s2=2+Math.random()*7;x.fillStyle=['rgba(244,236,150,.9)','rgba(96,120,22,.85)','rgba(190,120,50,.8)','rgba(236,240,120,.8)'][i%4];x.beginPath();x.arc(64+Math.cos(a)*r,64+Math.sin(a)*r,s2,0,6.283);x.fill();}
  for(i=0;i<14;i++){x.fillStyle='rgba(255,255,220,.55)';x.beginPath();x.arc(30+Math.random()*68,30+Math.random()*68,1.5+Math.random()*3,0,6.283);x.fill();}
  VOM.url=c.toDataURL('image/png');return VOM.tex=new THREE.CanvasTexture(c);
}
function vomSplat(x,y,z){
  if(VOM.S.length>=26){var o=VOM.S.shift();scene.remove(o.m);o.m.material.dispose();}
  var m=new THREE.Mesh(VOM.g||(VOM.g=new THREE.PlaneGeometry(1,1)),new THREE.MeshBasicMaterial({map:vomTex(),transparent:true,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-2,opacity:.9}));
  m.rotation.x=-Math.PI/2;m.rotation.z=Math.random()*6.28;m.position.set(x,y+.03,z);var s2=.35+Math.random()*.45;m.scale.set(s2,s2,1);scene.add(m);VOM.S.push({m:m,l:7,L:7});
}
function vomEmit(z,dt){
  if(!z.hb||!z.root)return;
  z.root.updateMatrixWorld(true);
  var h=VOM.h||(VOM.h=new THREE.Vector3());z.hb.getWorldPosition(h);
  var yw=z.root.rotation.y,fx=-Math.sin(yw),fz=-Math.cos(yw),sc=z.sc||1;
  h.x+=fx*.2*sc;h.z+=fz*.2*sc;h.y+=.02*sc;   // boca
  z.vacc=(z.vacc||0)+dt*75;var n=z.vacc|0;z.vacc-=n;
  for(var i=0;i<n&&VOM.P.length<150;i++){
    var sp=6+Math.random()*4,sd=(Math.random()-.5)*.45,ca=Math.cos(sd),sa=Math.sin(sd);
    var sm2=new THREE.SpriteMaterial({map:vomTex(),transparent:true,depthWrite:false,color:[0xffffff,0xe6ee9a,0xc8d45a][i%3]});
    var sp2=new THREE.Sprite(sm2);sp2.position.copy(h);var sz=(.14+Math.random()*.18)*sc;sp2.scale.set(sz,sz,1);scene.add(sp2);
    var L=.5+Math.random()*.35;
    VOM.P.push({s:sp2,vx:(fx*ca-fz*sa)*sp,vy:.4+Math.random()*1.4,vz:(fx*sa+fz*ca)*sp,l:L,L:L,sz:sz});
  }
}
function vomStep(dt){
  var i;
  for(i=VOM.P.length-1;i>=0;i--){
    var p=VOM.P[i],q=p.s.position;p.l-=dt;p.vy-=8*dt;q.x+=p.vx*dt;q.y+=p.vy*dt;q.z+=p.vz*dt;
    var gy=gh(q.x,q.z);
    if(p.l<=0||q.y<gy+.05){if(q.y<gy+.1&&Math.random()<.3)vomSplat(q.x,gy,q.z);scene.remove(p.s);p.s.material.dispose();VOM.P.splice(i,1);continue;}
    var u=p.l/p.L;p.s.material.opacity=Math.min(1,u*2.2);p.s.scale.setScalar(p.sz*(1+(1-u)*.8));
  }
  for(i=VOM.S.length-1;i>=0;i--){var o=VOM.S[i];o.l-=dt;if(o.l<=0){scene.remove(o.m);o.m.material.dispose();VOM.S.splice(i,1);continue;}o.m.material.opacity=Math.min(.9,o.l/o.L*1.8);}
}
function zAnim(z,dt,tm){
  if(!z.root)zMake(z);
  var T=ZT[z.t]||ZT.w,k=1-Math.exp(-dt*12),st=z.d?9:(z.st|0),id=z.id|0;
  z.x+=(z.tx-z.x)*k;z.z+=(z.tz-z.z)*k;z.yaw+=adiff(z.yaw,z.tyaw)*k;
  var sp=Math.hypot(z.x-z.px,z.z-z.pz)/Math.max(dt,.001);z.px=z.x;z.pz=z.z;z.sm+=(sp-z.sm)*Math.min(1,dt*8);
  if(z.mx){
    if(st!==z.ls){z.ls=st;if(st===3)z.sa++;var p=zPick(z,st,T);zPlay(z,p[0],p[1]);z.lp=p;}
    else if(st===3&&z.cur&&!z.cur.isRunning()){z.sa++;var p3=zPick(z,3,T);z.cur=null;zPlay(z,p3[0],p3[1]);z.lp=p3;}
    else if(st===1||st===2||st===6){var p2=zPick(z,st,T);if(p2[0]===z.lp[0])zPlay(z,p2[0],p2[1]);else{z.lp=p2;zPlay(z,p2[0],p2[1]);}}
    if(z.root.visible!==false)z.mx.update(dt);
  }
  if(z.ring)z.ring.visible=z.tag.visible=!z.d;
  var bs=z.sc,sx=bs,sz=bs;
  if(z.t==='x'){var br=1+.05*Math.sin(tm*3+id);sx=bs*1.4*br;sz=bs*1.45*br;}
  z.root.scale.set(sx,bs,sz);z.root.rotation.y=z.yaw;
  z.root.position.set(z.x,gh(z.x,z.z),z.z);
  if(st===12&&z.hb){z.vt=(z.vt||0)+dt;if(z.vt>.16&&z.root.visible!==false)vomEmit(z,dt);}else z.vt=0;
}
function zRemove(id){var z=zm.l[id];if(!z)return;if(z.mx)z.mx.stopAllAction();if(z.root)scene.remove(z.root);delete zm.l[id];}
function zClear(){for(var id in zm.l)zRemove(id);zm.l={};dropsClear();}
function startWave(){
  zm.wave++;zm.toSpawn=Math.min(70,Math.round((5+zm.wave*4)*(1+.15*DIFI)));zm.wvT=6;
  zm.tanks=(zm.wave%5===0)?(1+(zm.wave/10|0)):0;zm.horde=(zm.wave%3===0);zm.clr=0;
  addFeed('🧟 Onda '+zm.wave+'!'+(zm.horde?' 🚨 HORDA!':'')+(zm.tanks?' 👹 TANK!':''));bcast({t:'zw',w:zm.wave});if(P.dead)respawn(false,true);bcast({t:'rv'});
}
function resetZ(msg){if(P.dead)respawn(false);bcast({t:'rv'});zClear();zm.wave=0;zm.toSpawn=0;zm.wvT=5;zm.allDead=0;addFeed(msg);bcast({t:'zw',w:0,m:msg});}
function spawnZ(tg){
  var r=Math.random(),w=zm.wave,hc=w>=2?Math.min(.03*w+.02,.14):0,xc=w>=3?Math.min(.025*w,.11):0,cc=w>=4?Math.min(.02*w,.1):0,sc2=w>=5?Math.min(.012*w,.06):0,t='w';
  if(zm.tanks>0&&(zm.toSpawn<=zm.tanks||Math.random()<.2)){t='b';zm.tanks--;}
  else if(r<hc)t='r';else if(r<hc+xc)t='x';else if(r<hc+xc+cc)t='c';else if(r<hc+xc+cc+sc2)t='s';
  var a0=tg[Math.random()*tg.length|0],x=0,z=0,okp=false;
  okp=false;for(var i=0;i<80&&!okp;i++){var a=Math.random()*6.283,rr=(i<50?40:22)+Math.random()*(i<50?55:25);x=a0.x+Math.sin(a)*rr;z=a0.z+Math.cos(a)*rr;
    okp=free(x,z,1);for(var j=0;j<tg.length&&okp;j++)if(Math.hypot(tg[j].x-x,tg[j].z-z)<24)okp=false;}
  if(!okp){var rq3=SF.near(a0.x+30,a0.z+30,1,70)||SF.rp();x=rq3.x;z=rq3.z;}
  var id=zm.nid++,T=ZT[t],hy=Math.random()*6.28;
  // infectados comuns podem nascer parados/vagando (o "Diretor" os acorda depois); horda nasce já correndo
  var calm=false;
  zm.l[id]={id:id,x:x,z:z,tx:x,tz:z,px:x,pz:z,yaw:hy,tyaw:hy,hy:hy,t:t,hp:T.hp*(1+zm.wave*.1)*DIFM[DIFI],cd:1,d:0,dt:0,stk:0,stx:x,stz:z,side:0,sideT:0,
    st:0,dk:0,al:!calm,calm:calm,alT:(calm?22+Math.random()*30:0),wT:0,wdx:0,wdz:0,lt:0,sn:false,atk:0,stg:0,pj:null,pcd:2+Math.random()*2,vcd:3,scr:0,alD:-1,wx:0,wz:0,lostT:0,vom:0,rage:0,rise:0,fk:0,rv:0};
  if(!calm&&(t==='w'&&Math.random()<.25||t==='s'))zm.l[id].scr=t==='s'?1.3:.7;   // alguns gritam ao ser acordados
}
// ruído (tiros): acorda infectados em volta
var ZLD={pist:42,rev:62,smg:55,ak:72,dmr:78,lmg:84,shot:88,snip:100};
function zLoud(w){return 1e4;}   // tiros ouvidos em todo o mapa
function zNoise(x,z,r){
  for(var id in zm.l){var q=zm.l[id];if(q.d||q.al)continue;var d=Math.hypot(q.x-x,q.z-z);
    if(d<r&&Math.random()<(d<r*.55?1:1.6*(1-d/r)+.1)){var t=.08+d*.005+Math.random()*.35;if(q.alD<0||t<q.alD)q.alD=t;}}
}
function zAlert(q){if(q.al)return;q.al=true;q.calm=false;if(q.t==='w'&&Math.random()<.3)q.scr=.6;if(q.t==='s'){q.scr=1.3;zNoise(q.x,q.z,55);for(var i2 in zm.l){var o3=zm.l[i2];if(!o3.d&&Math.hypot(o3.x-q.x,o3.z-q.z)<40){o3.al=true;o3.calm=false;o3.rage=7;}}addFeed('😱 Screamer! A horda ficou furiosa!');}
  // o grito acorda os vizinhos (efeito dominó)
  for(var id in zm.l){var o=zm.l[id];if(o===q||o.d||o.al)continue;if(Math.hypot(o.x-q.x,o.z-q.z)<12&&o.alD<0)o.alD=.25+Math.random()*.5;}}
function zDamage(id,dmg,from,head){
  var z=zm.l[id];if(!z||(z.d&&!z.fk))return;var T=ZT[z.t]||ZT.w;
  if(z.fk){z.fk=0;z.rv=1;z.hp=0;}else z.hp-=dmg;
  if(z.hp<=0){
    if(z.t==='w'&&!z.rv&&!head&&zm.wave>=3&&Math.random()<.12){z.rv=1;z.fk=1;z.d=1;z.dt=0;z.dk=Math.random()*4|0;z.pj=null;z.hp=T.hp*(1+zm.wave*.1)*DIFM[DIFI]*.5;return;}
    z.d=1;z.dt=0;z.fk=0;z.dk=Math.random()*4|0;z.pj=null;netSend({t:'k',a:from,v:'Z',h:head?1:0});applyKill(from,'Z',head);dropRoll(z);if(z.t==='x')zBoom(z);return;}
  zAlert(z);
  var fp=from==='H'?P:(mp.rp[from]||null),nr=fp&&Math.hypot(z.x-fp.x,z.z-fp.z)<2.6;   // colado em você: não é empurrado nem interrompido fácil
  if(z.atk>0&&!head&&z.t!=='x'&&Math.random()<.7)return;   // segura o golpe em andamento
  z.atk=0;z.vom=0;
  if(fp){var ux=z.x-fp.x,uz=z.z-fp.z,ul=Math.hypot(ux,uz)||1,kb=(z.t==='b'?.08:.3)*Math.min(3,dmg)*(nr?.25:1);z.x+=ux/ul*kb;z.z+=uz/ul*kb;}
  z.stg=(z.t==='b'?.1:(z.t==='r'?.16:(dmg>=2?.42:.26)))*(nr?.5:1);z.hit=head?11:4;
  if(z.t==='r'&&z.pj){z.pj=null;}
}
var bileT=0,bileEl=null;
function setBile(t){bileT=Math.max(bileT,t);}
function bileStep(dt){
  if(!bileEl){bileEl=document.createElement('div');bileEl.style.cssText='position:fixed;inset:0;pointer-events:none;z-index:8;opacity:0;background:radial-gradient(ellipse at center,rgba(150,170,40,.35) 20%,rgba(110,140,20,.85) 100%);backdrop-filter:blur(3px);-webkit-backdrop-filter:blur(3px)';vomTex();var vim='url('+VOM.url+')';bileEl.style.background=vim+' 12% 22%/34vmin no-repeat,'+vim+' 82% 30%/40vmin no-repeat,'+vim+' 40% 78%/46vmin no-repeat,'+vim+' 90% 86%/30vmin no-repeat,radial-gradient(ellipse at center,rgba(150,170,40,.35) 20%,rgba(110,140,20,.85) 100%)';document.body.appendChild(bileEl);}
  if(bileT>0)bileT-=dt;bileEl.style.opacity=P.dead?0:Math.max(0,Math.min(.9,bileT/1.5));
}
function zTargets(){
  var tg=[],id;
  if(!P.dead)tg.push({id:'H',x:P.x,z:P.z,bile:bileT>0});
  for(id in mp.rp){var r=mp.rp[id];if(!r.dead&&r.init)tg.push({id:id,x:r.x,z:r.z,bile:(r.bileU||0)>Date.now()});}
  return tg;
}
function zWall(ax,az,bx,bz){ // parede entre dois pontos, ignorando as pontas (encostado em parede não trava o golpe)
  var d=Math.hypot(bx-ax,bz-az);if(d<1.2)return false;
  var n=Math.max(3,Math.ceil(d/.3)),s,c;
  for(s=1;s<n;s++){var u=s/n,x=ax+(bx-ax)*u,z=az+(bz-az)*u;if(Math.hypot(x-ax,z-az)<.4||Math.hypot(x-bx,z-bz)<.4)continue;var L=gl(x,z);for(c=0;c<L.length;c++){var k=L[c];if(!k.hi&&dk(k,x,z)<.08)return true;}}
  return false;
}
function zPushAt(px,pz,yaw){ // empurrão do jogador: afasta os zumbis da frente (tank mal se mexe)
  var fx=-Math.sin(yaw),fz=-Math.cos(yaw);
  for(var id in zm.l){var z=zm.l[id];if(z.d)continue;var dx=z.x-px,dz=z.z-pz,d=Math.hypot(dx,dz)||1;
    if(d>2.6||(dx*fx+dz*fz)/d<.2)continue;
    var k=z.t==='b'?.35:(z.t==='r'?.8:1);
    z.pvx=dx/d*6.5*k;z.pvz=dz/d*6.5*k;z.stg=Math.max(z.stg||0,z.t==='b'?.3:.55);z.hit=4;z.atk=0;z.vom=0;z.pj=null;z.cd=Math.max(z.cd,.7);zAlert(z);}
}
function zHurt(best,dm,kx,kz){
  if(best.id==='H'){if(!P.dead&&Date.now()>mp.prot){hurt(dm*(pu.guard>Date.now()?.65:1),0);if(kx){P.x+=kx;P.z+=kz;}}}
  else netTo(best.id,{t:'zh',dmg:dm,kx:kx||0,kz:kz||0});
}
function zBile(best,t){
  if(best.id==='H')setBile(t);else{var r=mp.rp[best.id];if(r)r.bileU=Date.now()+t*1000;netTo(best.id,{t:'zb',s:t});}
}
function zHostTick(dt){
  PNB=2;
  var tg=zTargets(),id,z,i,c,alive=0;
  for(id in zm.l)if(!zm.l[id].d||zm.l[id].fk)alive++;
  if(!tg.length){zm.allDead+=dt;if(zm.allDead>4)resetZ('💀 Todos caíram! Reiniciando…');}else zm.allDead=0;
  if(tg.length&&zm.toSpawn<=0&&alive===0){if(zm.wave>0&&!zm.clr){zm.clr=1;if(zm.wave%2===0){dropAt(tg[0].x+2,tg[0].z,'ammo');if(zm.wave%4===0)dropAt(tg[0].x-2,tg[0].z,'med');addFeed('📦 Suprimentos lançados!');}}zm.wvT-=dt;if(zm.wvT<=0)startWave();}
  if(zm.toSpawn>0&&tg.length){while(zm.toSpawn>0){spawnZ(tg);zm.toSpawn--;}}
  zm.left=alive+zm.toSpawn;dropAge(dt);zm.cd=(zm.toSpawn<=0&&alive===0)?Math.ceil(Math.max(0,zm.wvT)):0;
  for(id in zm.l){
    z=zm.l[id];
    if(z.d){z.dt+=dt;z.tx=z.x;z.tz=z.z;z.st=9;if(z.fk&&z.dt>2.6){z.d=0;z.fk=0;z.rise=1.7;z.al=true;z.st=10;}else if(!z.fk&&z.dt>3.5)zRemove(id);continue;}
    if(z.rage>0)z.rage-=dt;
    var T=ZT[z.t]||ZT.w,best=null,bd=1e9;
    for(i=0;i<tg.length;i++){var d2=Math.hypot(tg[i].x-z.x,tg[i].z-z.z)*(tg[i].bile?.35:1);if(d2<bd){bd=d2;best=tg[i];}}
    if(!best){z.tx=z.x;z.tz=z.z;continue;}
    var dx=best.x-z.x,dz=best.z-z.z,d=Math.hypot(dx,dz)||1,ux=dx/d,uz=dz/d,faceT=Math.atan2(-dx,-dz);
    var want=z.hy,rate=7,spd=0,st=0,mx=0,mz=0,hasMv=false;
    // ---------- percepção (visão ampla, ruído, bile, Diretor) ----------
    if(!z.al){
      z.alT-=dt;if(z.alD>=0){z.alD-=dt;if(z.alD<0){z.alD=-1;zAlert(z);}}
      z.lt-=dt;
      if(z.lt<=0){z.lt=.25+Math.random()*.1;
        z.sn=d<T.sight&&(d<5||Math.abs(adiff(z.hy,faceT))<T.fov)&&los(z.x,z.z,best.x,best.z,gh(z.x,z.z)+1.5,gh(best.x,best.z)+1.4);}
      if(z.sn||(z.calm&&z.alT<=0)||best.bile&&d<60)zAlert(z);
    }
    if(z.stg>0)z.stg-=dt;
    if(z.rise>0){z.rise-=dt;st=10;spd=0;}
    else if(z.vom>0){z.vom-=dt;st=12;spd=0;want=faceT;rate=9;}
    else if(z.scr>0&&z.al){z.scr-=dt;st=7;want=faceT;rate=9;}   // grito: parado, olhando a presa
    else if(z.stg>0){st=z.hit||4;spd=-2.2;want=z.hy;}              // cambaleando para trás
    else if(!z.al){
      // ---------- ocioso / vagando ----------
      z.wT-=dt;
      if(z.wT<=0){z.wT=3+Math.random()*5;if(Math.random()<.45){z.wx=0;z.wz=0;}else{var wa=Math.random()*6.283;z.wx=Math.sin(wa);z.wz=Math.cos(wa);}}
      if(z.wx||z.wz){if(pnBl(z.x+z.wx*1.4,z.z+z.wz*1.4))z.wT=0;want=Math.atan2(-z.wx,-z.wz);rate=2;spd=T.wsp;st=1;mx=z.wx;mz=z.wz;hasMv=true;if(Math.abs(adiff(z.hy,want))>.7){spd=0;st=0;}}
      else{st=0;want=z.hy+Math.sin(z.wT*.7+z.id)*.15;rate=1;}
    }else{
      // ---------- caçando ----------
      var sp0=T.sp*1.06*(1+Math.min(zm.wave,12)*.008+.03*DIFI)*(z.rage>0?1.25:1);
      if(z.t==='b'&&z.hp<T.hp*(1+zm.wave*.1)*DIFM[DIFI]*.5)sp0*=1.2;   // tank enfurecido
      want=faceT;rate=z.t==='b'?5:9;
      var rng=z.t==='b'?2.7:(z.t==='r'?1.85:(z.t==='c'?1.5:1.75));
      if(z.atk>0){ // golpe em andamento (anima o arranhão) — dano no fim do wind-up
        z.atk-=dt;st=3;spd=0;
        if(z.atk<=0){
          z.atk=0;z.cd=T.cd*.85*(.85+Math.random()*.3);
          if(d<rng+.9&&!zWall(z.x,z.z,best.x,best.z)){
            var dm=T.dm*1.15*(1+zm.wave*.035+.2*DIFI);
            if(z.t==='b'){zHurt(best,dm,ux*2.6,uz*2.6);shk=Math.max(shk,.7);}else zHurt(best,dm);
          }
        }
      }else if(z.t==='r'&&z.pj){ // hunter no ar
        var pj=z.pj;pj.t+=dt;var u=Math.min(1,pj.t/pj.dur);
        z.x=pj.sx+(pj.ex-pj.sx)*u;z.z=pj.sz+(pj.ez-pj.sz)*u;st=5;hasMv=false;spd=0;want=Math.atan2(-(pj.ex-pj.sx),-(pj.ez-pj.sz));rate=20;
        if(u>=1){z.pj=null;z.pcd=5+Math.random()*2.5;z.cd=.15;if(d<1.9){zHurt(best,T.dm*1.2);}}
      }else{
        z.pcd-=dt;z.vcd-=dt;z.cd-=dt;
        // visão do alvo p/ desvio de obstáculos (4 Hz)
        z.lt-=dt;if(z.lt<=0){z.lt=.25+Math.random()*.1;z.sn=los(z.x,z.z,best.x,best.z,gh(z.x,z.z)+1.2,gh(best.x,best.z)+1.2);}
        var wlB=d<rng+.3&&zWall(z.x,z.z,best.x,best.z);   // parede entre o zumbi e a presa
        if(z.t==='r'&&d>3.5&&d<11&&z.pcd<=0&&z.sn&&pnLos(z.x,z.z,best.x,best.z)){ // salto (pounce)
          z.pj={t:0,dur:.5+d*.04,sx:z.x,sz:z.z,ex:best.x-ux*.8,ez:best.z-uz*.8};st=5;
        }else if(z.t==='x'&&d<8.5&&z.vcd<=0&&z.sn){ // boomer vomita: cega e chama a horda
          z.vcd=9;z.atk=0;z.scr=0;z.vom=.9;st=12;spd=0;zBile(best,6.5);zNoise(best.x,best.z,70);
          for(var q2 in zm.l){var o=zm.l[q2];if(!o.d&&Math.hypot(o.x-best.x,o.z-best.z)<45){o.al=true;o.calm=false;}}
          addFeed('🤢 Boomer vomitou! A horda está vindo!');
        }else if(d<rng&&z.cd<=0&&z.t!=='x'&&!wlB){z.atk=T.wu;st=3;spd=0;}
        else if(d<rng&&z.t==='x'&&z.cd<=0&&!wlB){z.atk=T.wu;st=3;spd=0;z.cd=1.2;}
        else if(d>.9||wlB){
          spd=sp0;st=2;
          if(z.t==='r'&&d>14){spd=sp0*.55;st=6;}   // hunter espreita agachado antes de saltar
          {var tg2=navWp(z,best.x,best.z,dt);var sx=tg2.x-z.x,sz=tg2.z-z.z,sl=Math.hypot(sx,sz)||1;mx=sx/sl;mz=sz/sl;hasMv=true;want=Math.atan2(-mx,-mz);}
        }else st=3;
        if(z.t==='x'&&z.cd>0&&d<rng)st=3;
        if(z.sideT>0&&hasMv===false&&spd>0){z.sideT-=dt;var cs=Math.cos(1.2*z.side),sn=Math.sin(1.2*z.side);mx=ux*cs-uz*sn;mz=ux*sn+uz*cs;hasMv=true;}
      }
    }
    // ---------- movimento ----------
    var dh=adiff(z.hy,want);z.hy+=Math.max(-rate*dt,Math.min(rate*dt,dh));
    if(!z.pj){
      if(z.pvx||z.pvz){z.x+=z.pvx*dt;z.z+=z.pvz*dt;var pdc=Math.exp(-dt*6.5);z.pvx*=pdc;z.pvz*=pdc;if(Math.abs(z.pvx)+Math.abs(z.pvz)<.08)z.pvx=z.pvz=0;}
      if(spd>0||spd<0){
        var vx,vz;
        if(spd<0){vx=Math.sin(z.hy)*(-spd);vz=Math.cos(z.hy)*(-spd);}
        else if(hasMv){vx=mx*spd;vz=mz*spd;}
        else{vx=ux*spd;vz=uz*spd;}
        z.x+=vx*dt;z.z+=vz*dt;
      }
      for(var oj in zm.l){var o2=zm.l[oj];if(o2===z||o2.d)continue;var ox=z.x-o2.x,oz=z.z-o2.z,od=Math.hypot(ox,oz),rr=(z.t==='b'||o2.t==='b')?1.1:.7;if(od<rr&&od>.001){z.x+=ox/od*(rr-od)*.5;z.z+=oz/od*(rr-od)*.5;}}
      for(c=0;c<colliders.length;c++){var cc=colliders[c];if(!cc.hi&&Math.abs(cc.x-z.x)<cc.r+.9&&Math.abs(cc.z-z.z)<cc.r+.9)pushK(cc,z,z.t==='b'?.7:.5);}
      for(c=0;c<cars.length;c++)carPush(cars[c],z,.5);
    }
    z.x=Math.max(-98,Math.min(98,z.x));z.z=Math.max(-98,Math.min(98,z.z));
    if(z.al&&!z.pj){z.stk+=dt;if(z.stk>1){if(Math.hypot(z.x-z.stx,z.z-z.stz)<.6&&d>2){z.side=Math.random()<.5?-1:1;z.sideT=1.4;}z.stx=z.x;z.stz=z.z;z.stk=0;}}
    z.st=st;z.tyaw=z.hy;z.tx=z.x;z.tz=z.z;
  }
  zm.sendT-=dt;
  if(zm.sendT<=0){zm.sendT=.1;var a=[];for(id in zm.l){z=zm.l[id];a.push([z.id,r1(z.x),r1(z.z),r2(z.hy),z.t,z.d?1:0,z.st|0,z.dk|0]);}var dr=[];for(id in zm.dr){var q=zm.dr[id];dr.push([q.id,q.t,r1(q.x),r1(q.z)]);}netSend({t:'z',w:zm.wave,l:zm.left,c:zm.cd,a:a,dr:dr});}
}
function zRecv(m){
  zm.wave=m.w;zm.left=m.l;zm.cd=m.c||0;drRecv(m.dr||[]);var seen={};
  m.a.forEach(function(e){var id=e[0];seen[id]=1;var z=zm.l[id];if(!z)z=zm.l[id]={id:id,x:e[1],z:e[2],tx:e[1],tz:e[2],px:e[1],pz:e[2],yaw:e[3],tyaw:e[3],t:e[4],d:0,hp:1};z.tx=e[1];z.tz=e[2];z.tyaw=e[3];z.d=e[5];z.st=e[6]|0;z.dk=e[7]|0;});
  for(var id in zm.l)if(!seen[id])zRemove(id);
}
function zomHit(p,b){
  for(var id in zm.l){var z=zm.l[id];if(z.d&&!z.fk)continue;var T=ZT[z.t]||ZT.w,gy=gh(z.x,z.z);
    if(Math.hypot(p.x-z.x,p.z-z.z)<(z.t==='x'?.85:(z.t==='c'?.55:.6))*T.sc&&p.y>gy&&p.y<gy+T.hh*T.sc*(z.st===6?.8:1)){
      var head=p.y>gy+T.hh*T.sc*(z.st===6?.8:1)*.8,dmg=b.d*(head?3:1)*pu.perm*(pu.dmg>Date.now()?1.3:1);pts+=10;
      if(mp.host)zDamage(id,dmg,'H',head);else toHost({t:'zd',id:+id,dmg:dmg,h:head?1:0});
      return true;}}
  return false;
}

// ===== rede =====
function toHost(m){if(mp.hostConn&&mp.hostConn.open)try{mp.hostConn.send(m);}catch(e){}}
function bcast(m,except){for(var id in mp.conns){if(id!==except&&mp.conns[id].open)try{mp.conns[id].send(m);}catch(e){}}}
function netSend(m){if(mp.host)bcast(m);else toHost(m);}
function netTo(id,m){if(mp.host){if(mp.conns[id]&&mp.conns[id].open)try{mp.conns[id].send(m);}catch(e){}}else toHost(m);}
function addFeed(s){feedL.push({s:s,t:5});if(feedL.length>4)feedL.shift();renderFeed();}
function renderFeed(){feedEl.innerHTML=feedL.map(function(f){return '<div>'+esc(f.s)+'</div>';}).join('');}
function updCount(){pcount.textContent=mp.active?'👥 '+Object.keys(mp.players).length:'';}
function applyKill(a,v,h){
  if(v==='Z'){var pz=mp.players[a];if(pz)pz.k++;if(a===mp.myId){kills++;pts+=h?100:60;if(MPX.hm)MPX.hm(9);hudHp();var W2=AM[cw];if(W2)W2.res=Math.min(W2.mag*6,W2.res+Math.ceil(W2.mag*.2));}return;}
  var pvv=mp.players[v],pa=a&&mp.players[a];
  if(pvv)pvv.d++;if(pa)pa.k++;
  if(a&&a===mp.myId){kills++;cash+=60;hudHp();}
  addFeed(pa?'🔫 '+pa.n+' → '+(pvv?pvv.n:'?'):'💀 '+(pvv?pvv.n:'Jogador')+' foi derrotado');
  if(mp.rp[v])mp.rp[v].dead=true;
}
function handle(m){
  switch(m.t){
    case 's':remoteState(m);break;
    case 'f':if(m.id!==mp.myId){remoteFire(m);if(mp.host&&zm.on&&m.o)zNoise(+m.o[0],+m.o[2],zLoud(m.w));}break;
    case 'h':if(m.to===mp.myId&&!P.dead&&mp.opts.pvp&&Date.now()>mp.prot){mp.lastBy=m.from;mp.lastByT=Date.now();hurt(m.dmg,m.hy);}break;
    case 'k':applyKill(m.a,m.v,m.h);break;
    case 'rv':if(P.dead&&zm.on)respawn(false,true);break;case 'fx':applyFx(m.k,m.by);break;case 'zx':boomFx(m.x,m.z);break;case 'z':if(zm.on&&!mp.host)zRecv(m);break;
    case 'zh':if(!P.dead&&Date.now()>mp.prot){hurt((+m.dmg||10)*(pu.guard>Date.now()?.65:1),0);var kx=Math.max(-4,Math.min(4,+m.kx||0)),kz=Math.max(-4,Math.min(4,+m.kz||0));if(kx||kz){P.x+=kx;P.z+=kz;}}break;case 'zb':setBile(Math.min(10,+m.s||6));break;
    case 'zw':if(m.m)addFeed(m.m);else addFeed('🧟 Onda '+m.w+'!');if(m.w===0&&!mp.host)zClear();break;
  }
}
function hostGot(m,from){
  if(m.t==='s'||m.t==='f'||m.t==='k'){m.id=from;if(m.t==='k')m.v=from;bcast(m,from);handle(m);}
  else if(m.t==='h'){m.from=from;if(m.to==='H')handle(m);else netTo(m.to,m);}
  else if(m.t==='zd'){if(zm.on)zDamage(m.id,Math.min(+m.dmg||1,500),from,!!m.h);}else if(m.t==='pk'){pickDrop(m.id,from);}else if(m.t==='zq'){if(zm.on&&isFinite(+m.x)&&isFinite(+m.z)&&isFinite(+m.yw))zPushAt(+m.x,+m.z,+m.yw);}
  else if(m.t==='ping'){netTo(from,{t:'pong',ts:m.ts});}
}
function clientGot(m){
  if(!m||typeof m!=='object')return;
  switch(m.t){
    case 'w':mp.myId=m.id;mp.opts=m.o;mp.players=m.pl;mp.joining=false;mp.active=true;if(m.st){beginGame();}else showLobby();break;
    case 'r':mp.players=m.pl;pruneRemotes();renderLobby();updCount();break;
    case 'start':if(inMenu)beginGame();break;
    case 'pong':mp.ping=Date.now()-m.ts;break;
    case 'full':fail('A sala está cheia.');break;
    default:handle(m);
  }
}
function genCode(){var a='ABCDEFGHJKLMNPQRSTUVWXYZ23456789',s='';for(var i=0;i<5;i++)s+=a[Math.random()*a.length|0];return s;}
function fail(msg){leaveNet();show('home');note('mp-note',msg);note('mp-jnote',msg);note('mp-cnote',msg);}
function leaveNet(){
  mp.active=false;mp.joining=false;var pr=mp.peer;mp.peer=null;mp.hostConn=null;
  try{if(pr)pr.destroy();}catch(e){}
  for(var id in mp.rp)rmRemote(id);
  zClear();zm.on=false;zinfo.hidden=true;restoreCars();stationsOff();
  mp.conns={};mp.players={};mp.rp={};mp.host=false;mp.started=false;mp.myId='';mp.opts={pvp:false,bots:true,zm:false};mp.nextId=0;mp.nextIdx=0;feedL=[];renderFeed();updCount();
}
function dropPlayer(id){
  var p=mp.players[id];delete mp.conns[id];delete mp.players[id];rmRemote(id);
  bcast({t:'r',pl:mp.players});renderLobby();updCount();if(p&&mp.started)addFeed('👋 '+p.n+' saiu');
}
function onIncoming(conn){
  var id=null;
  conn.on('data',function(m){
    if(!m||typeof m!=='object')return;
    if(m.t==='hello'&&!id){
      if(Object.keys(mp.players).length>=8){try{conn.send({t:'full'});}catch(e){}setTimeout(function(){conn.close();},400);return;}
      id='p'+(++mp.nextId);mp.conns[id]=conn;mp.players[id]={n:cleanName(m.n),k:0,d:0,idx:++mp.nextIdx,sk:cleanSk(m.sk)};
      conn.send({t:'w',id:id,o:mp.opts,pl:mp.players,st:mp.started?1:0});
      bcast({t:'r',pl:mp.players},id);renderLobby();updCount();if(mp.started)addFeed('👋 '+mp.players[id].n+' entrou');
      return;
    }
    if(id)hostGot(m,id);
  });
  conn.on('close',function(){if(id&&mp.conns[id])dropPlayer(id);});
  conn.on('error',function(){});
}
function modeText(){return ['','🔥 ','💀 '][mp.opts.dif|0]+(mp.opts.zm?'🧟 Zumbis':mp.opts.pvp?'⚔️ PvP':'🤝 Cooperativo')+(mp.opts.zm?'':' · Soldados IA '+(mp.opts.bots?'ligados':'desligados'));}
var PCFG={debug:0,config:{iceTransportPolicy:'all',iceCandidatePoolSize:4,iceServers:[{urls:['stun:stun.l.google.com:19302','stun:stun1.l.google.com:19302','stun:global.stun.twilio.com:3478','stun:stun.cloudflare.com:3478']},{urls:['turn:openrelay.metered.ca:80','turn:openrelay.metered.ca:443','turn:openrelay.metered.ca:443?transport=tcp','turns:openrelay.metered.ca:443?transport=tcp'],username:'openrelayproject',credential:'openrelayproject'},{urls:['turn:global.relay.metered.ca:80','turn:global.relay.metered.ca:443?transport=tcp'],username:'openrelayproject',credential:'openrelayproject'}]}};

// ===== diretório de salas (registro descentralizado via PeerJS) =====
var DIR={peer:null,isHub:false,conn:null,rooms:{},list:[],reg:false,retry:0};
var HUBID='m3d-hub-v1';
function dirClean(){var n=Date.now();for(var k in DIR.rooms)if(n-DIR.rooms[k].ts>16000)delete DIR.rooms[k];}
function dirRows(){dirClean();return Object.keys(DIR.rooms).map(function(k){return DIR.rooms[k];});}
function dirStart(){
  if(!window.Peer||DIR.peer)return;
  var pr=new Peer(HUBID,PCFG);DIR.peer=pr;DIR.isHub=false;
  pr.on('open',function(){DIR.isHub=true;DIR.conn=null;});
  pr.on('connection',function(c){
    c.on('data',function(m){
      if(!m||typeof m!=='object')return;
      if(m.t==='reg'&&/^[A-Z0-9]{5}$/.test(m.code||'')){c.__code=m.code;DIR.rooms[m.code]={code:m.code,name:String(m.name||'').slice(0,12),mode:String(m.mode||'').slice(0,20),n:m.n|0,st:m.st?1:0,ts:Date.now()};}
      else if(m.t==='unreg'){delete DIR.rooms[m.code];}
      else if(m.t==='list'){try{c.send({t:'rooms',l:dirRows()});}catch(e){}}
    });
    c.on('close',function(){if(c.__code)delete DIR.rooms[c.__code];});
    c.on('error',function(){});
  });
  pr.on('error',function(err){
    if(DIR.peer!==pr)return;
    try{pr.destroy();}catch(e){}DIR.peer=null;DIR.isHub=false;
    if(err&&err.type==='unavailable-id')dirClient();else setTimeout(dirStart,8000);
  });
  pr.on('disconnected',function(){if(DIR.isHub)try{pr.reconnect();}catch(e){}});
}
function dirClient(){
  if(!window.Peer||DIR.peer)return;
  var pr=new Peer(PCFG);DIR.peer=pr;
  function bad(){if(DIR.peer!==pr)return;try{pr.destroy();}catch(e){}DIR.peer=null;DIR.conn=null;DIR.reg=false;setTimeout(dirStart,2500+Math.random()*3000);}
  pr.on('open',function(){
    var c=pr.connect(HUBID,{serialization:'json',reliable:true});
    var to=setTimeout(function(){if(!c.open)bad();},9000);
    c.on('open',function(){clearTimeout(to);DIR.conn=c;DIR.reg=false;dirRefresh();});
    c.on('data',function(m){if(m&&m.t==='rooms'&&Array.isArray(m.l)){DIR.list=m.l;dirRender();}});
    c.on('close',bad);c.on('error',bad);
  });
  pr.on('error',bad);
}
function dirSend(m){if(DIR.conn&&DIR.conn.open)try{DIR.conn.send(m);}catch(e){}}
function dirRefresh(){if(DIR.isHub){DIR.list=dirRows();dirRender();}else dirSend({t:'list'});}
function dirTick(){
  if(!DIR.peer)return;
  var host=mp.host&&mp.active&&mp.code&&mp.peer;
  if(host){
    var r={t:'reg',code:mp.code,name:(mp.players.H&&mp.players.H.n)||'Host',mode:mp.opts.zm?'🧟 Zumbis':mp.opts.pvp?'⚔️ PvP':'🤝 Coop',n:Object.keys(mp.players).length,st:mp.started?1:0};
    if(DIR.isHub){r.ts=Date.now();DIR.rooms[r.code]=r;}else dirSend(r);
    DIR.reg=mp.code;
  }else if(DIR.reg){
    if(DIR.isHub)delete DIR.rooms[DIR.reg];else dirSend({t:'unreg',code:DIR.reg});DIR.reg=false;
  }
}
function dirRender(){
  var el=$('rm-list');if(!el)return;
  var l=(DIR.list||[]).filter(function(r){return r.n<8;});
  if(!DIR.peer||(!DIR.isHub&&!DIR.conn))el.innerHTML='<div class="mphint">Conectando ao diretório…</div>';
  else if(!l.length)el.innerHTML='<div class="mphint">Nenhuma sala aberta agora.</div>';
  else el.innerHTML=l.map(function(r){return '<div class="pr rmrow" data-c="'+esc(r.code)+'" style="cursor:pointer"><span>'+esc(r.mode)+' · '+esc(r.name)+(r.st?' (em jogo)':'')+'</span><b>'+(r.n|0)+'/8</b></div>';}).join('');
}
setTimeout(dirStart,600);setInterval(dirTick,3000);
setInterval(function(){var j=$('mp-join');if(j&&!j.hidden)dirRefresh();},2500);
document.addEventListener('click',function(e){var r=e.target.closest&&e.target.closest('.rmrow');if(!r)return;var c=r.getAttribute('data-c');$('mp-code').value=c;joinRoom(c);});
function createRoom(){
  if(!window.Peer){note('mp-cnote','A biblioteca de rede não carregou. Verifique sua internet e recarregue.');return;}
  var name=getName(),tries=0;
  mp.opts={pvp:optMode==='pvp',zm:optMode==='zombie',bots:optMode==='zombie'?false:optBots,dif:optDif};mp.host=true;mp.myId='H';mp.players={H:{n:name,k:0,d:0,idx:0,sk:mySkv}};mp.conns={};
  note('mp-cnote','Criando sala…');
  function open(){
    mp.code=genCode();var pr=new Peer('m3d-'+mp.code,PCFG);mp.peer=pr;
    pr.on('open',function(){if(mp.peer!==pr)return;mp.active=true;note('mp-cnote','');showLobby();});
    pr.on('connection',onIncoming);
    pr.on('error',function(err){
      if(mp.peer!==pr)return;
      if(err&&err.type==='unavailable-id'&&tries++<5){try{pr.destroy();}catch(e){}open();return;}
      fail('Erro de rede ('+(err&&err.type||'?')+'). Tente de novo.');
    });
    pr.on('disconnected',function(){try{pr.reconnect();}catch(e){}});
  }
  open();
}
function joinRoom(code){
  if(!window.Peer){note('mp-jnote','A biblioteca de rede não carregou. Verifique sua internet e recarregue.');return;}
  var name=getName();mp.joining=true;mp.code=code;note('mp-jnote','Conectando…');
  var pr=new Peer(PCFG);mp.peer=pr;
  var to=setTimeout(function(){if(mp.peer===pr&&mp.joining)fail('Sem resposta da sala. Confira o código.');},30000);
  pr.on('open',function(){
    var c=pr.connect('m3d-'+code,{serialization:'json',reliable:true});mp.hostConn=c;
    c.on('open',function(){clearTimeout(to);c.send({t:'hello',n:name,sk:mySkv});});
    c.on('data',clientGot);c.on('error',function(){if(mp.peer===pr&&mp.joining)fail('Falha ao conectar com o host. Tente de novo.');});
    c.on('close',function(){if(mp.peer===pr&&(mp.active||mp.joining)){toMenu('A sala foi encerrada pelo host.');}});
  });
  pr.on('error',function(err){clearTimeout(to);if(mp.peer!==pr)return;fail(err&&err.type==='peer-unavailable'?'Sala não encontrada. Confira o código.':'Erro de rede ('+(err&&err.type||'?')+').');});
}

// ===== menu / lobby / pausa =====
function renderLobby(){
  var h='';for(var id in mp.players)h+='<div class="pr"><span>'+(id==='H'?'👑 ':'🎮 ')+esc(mp.players[id].n)+(id===mp.myId?' (você)':'')+'</span></div>';
  $('lb-list').innerHTML=h;$('lb-n').textContent=Object.keys(mp.players).length;
  if(stgMode==='lobby')stageRebuild();
}
function roomLink(){return location.href.split('#')[0]+'#'+mp.code;}
function mkQR(){var u=roomLink(),box=$('lb-qrimg');$('lb-link').textContent=u;box.innerHTML='';
  try{if(window.qrcode){var q=qrcode(0,'M');q.addData(u);q.make();box.innerHTML=q.createImgTag(5,0);return;}}catch(e){}
  var i=new Image();i.width=180;i.height=180;i.src='https://api.qrserver.com/v1/create-qr-code/?size=180x180&data='+encodeURIComponent(u);box.appendChild(i);}
function showLobby(){
  $('lb-code').textContent=mp.code;mkQR();$('lb-opts').textContent=modeText();
  $('b-start').hidden=!mp.host;$('lb-wait').hidden=mp.host;show('lobby');renderLobby();
}
function refreshPause(){
  $('b-gfx').textContent='🎨 Gráficos: '+QN[gq];$('b-cam').textContent='📷 Câmera: '+(tps?'3ª pessoa':'1ª pessoa');
  if(!mp.active){$('pz-room').textContent='Modo solo';$('pz-list').innerHTML='';return;}
  $('pz-room').textContent='Sala '+mp.code+' · '+modeText()+(mp.host?'':' · ping '+mp.ping+' ms')+' · abates / mortes';
  var rows=Object.keys(mp.players).map(function(id){return {id:id,p:mp.players[id]};}).sort(function(a,b){return b.p.k-a.p.k;});
  $('pz-list').innerHTML=rows.map(function(r){return '<div class="pr"><span>'+(r.id==='H'?'👑 ':'')+esc(r.p.n)+(r.id===mp.myId?' (você)':'')+'</span><b>'+r.p.k+' / '+r.p.d+'</b></div>';}).join('');
}
function togglePause(){
  if(inMenu)return;
  paused=!paused;pauseEl.hidden=!paused;
  if(paused){resetAll();for(var k in keys)keys[k]=0;refreshPause();}
}
function clearBots(){
  for(var i=0;i<enemies.length;i++){var e=enemies[i];scene.remove(e.g);if(e.parts&&e.parts.gn)scene.remove(e.parts.gn);}
  enemies.length=0;spawnQ.length=0;
  for(var j=0;j<cars.length;j++){if(cars[j].crew)cars[j].crew=[];if(cars[j].want)cars[j].want=[];}
  for(var q=0;q<ebul.length;q++)scene.remove(ebul[q].m);ebul.length=0;
}
function spawnPt(first){
  if(!mp.active||first){var idx=mp.active&&mp.players[mp.myId]?mp.players[mp.myId].idx:0,a=idx*2.4,r=idx?3.2:0;return {x:SF.sp.x+Math.sin(a)*r,z:SF.sp.z+Math.cos(a)*r,yaw:Math.PI};}
  for(var t=0;t<80;t++){
    var rq4=SF.rp(),x=rq4.x,z=rq4.z;if(!free(x,z,1.5))continue;
    var ok=true;for(var id in mp.rp){if(Math.hypot(mp.rp[id].x-x,mp.rp[id].z-z)<35){ok=false;break;}}
    if(ok)return {x:x,z:z,yaw:Math.random()*6.28};
  }
  return {x:SF.sp.x,z:SF.sp.z,yaw:Math.PI};
}
function respawn(first,keep){
  P.hp=100;P.dead=false;P.ar=0;P.hm=0;P.sta=100;sprLock=false;sprT=false;
  seq=null;if(vm!=='foot')setVM('foot');
  if(!keep)for(var k in AM){AM[k].cur=AM[k].mag;AM[k].res=k==='pist'?60:AM[k].mag*3;}
  if(!keep){inv=['pist'];equip(0);kits=1;}healT=0;rl=0;
  var s=spawnPt(first);P.x=s.x;P.z=s.z;P.gy=gh(s.x,s.z);py=0;pv=0;landK=0;ch=0;crouch=false;adsOn=false;P.yaw=s.yaw;P.pitch=0;
  overEl.style.display='none';dmgA=0;hudHp();mp.prot=Date.now()+2500;
}
function beginGame(){
  unlockAudio();goFS();stageSet('');
  if(mp.active)mp.started=true;
  zm.on=mp.active&&!!mp.opts.zm;zClear();
  if(zm.on){zm.wave=0;zm.toSpawn=0;zm.wvT=5;zm.allDead=0;zm.nid=1;}
  DIFI=mp.active?(mp.opts.dif|0):optDif;botsOn=mp.active?(!!mp.opts.bots&&!mp.opts.zm):true;
  clearBots();if(botsOn){for(var i=0;i<NEN;i++)spawn(28);}
  respawn(true);zombieSetup();
  inMenu=false;paused=false;pauseEl.hidden=true;mpEl.hidden=true;document.body.classList.remove('menu');
  gun.visible=true;
  hintEl.style.opacity=1;clearTimeout(hintT);hintT=setTimeout(function(){hintEl.style.opacity=0;},12000);
  updCount();mp.sendT=0;
}
function toMenu(msg){
  leaveNet();paused=false;pauseEl.hidden=true;inMenu=true;document.body.classList.add('menu');mpEl.hidden=false;
  gun.visible=false;resetAll();for(var k in keys)keys[k]=0;overEl.style.display='none';
  show('home');note('mp-note',msg||'');
}
function copyText(s){
  try{if(navigator.clipboard&&navigator.clipboard.writeText){navigator.clipboard.writeText(s);return;}}catch(e){}
  var t=document.createElement('textarea');t.value=s;document.body.appendChild(t);t.select();try{document.execCommand('copy');}catch(e){}document.body.removeChild(t);
}
function seg(id,cb){var el=$(id);el.addEventListener('click',function(e){var b=e.target.closest('button');if(!b)return;[].forEach.call(el.children,function(x){x.classList.remove('on');});b.classList.add('on');cb(b.dataset.v);});}
var optDif=0;function setDif(v){optDif=v;[].forEach.call(document.querySelectorAll('#o-dif-h button,#o-dif-c button'),function(b){b.classList.toggle('on',+b.dataset.v===v);});}
['o-dif-h','o-dif-c'].forEach(function(id){$(id).addEventListener('click',function(e){var b=e.target.closest('button');if(b)setDif(+b.dataset.v);});});
seg('o-mode',function(v){optMode=v;});seg('o-bots',function(v){optBots=v==='1';});
[].forEach.call(document.querySelectorAll('[data-back]'),function(b){b.onclick=function(){show('home');};});
$('b-solo').onclick=function(){getName();leaveNet();beginGame();};
$('b-create').onclick=function(){note('mp-cnote','');show('create');};
$('b-join').onclick=function(){note('mp-jnote','');show('join');};
$('b-docreate').onclick=function(){unlockAudio();createRoom();};
$('b-rmref').onclick=function(){dirRefresh();};$('b-dojoin').onclick=function(){unlockAudio();var c=$('mp-code').value.toUpperCase().replace(/[^A-Z0-9]/g,'');if(c.length!==5){note('mp-jnote','Digite o código de 5 caracteres.');return;}joinRoom(c);};
$('b-copy').onclick=function(){copyText(roomLink());var b=this;b.textContent='✅ Copiado!';setTimeout(function(){b.textContent='📋 Copiar';},1500);};
$('b-share').onclick=function(){var tx='Entre na minha sala do Mundo 3D! Código: '+mp.code+' '+roomLink();if(navigator.share)navigator.share({title:'Mundo 3D',text:tx}).catch(function(){});else copyText(tx);};
$('b-start').onclick=function(){if(!mp.host)return;mp.started=true;bcast({t:'start'});beginGame();};
$('b-lobby-leave').onclick=function(){leaveNet();show('home');};
$('pbtn').onclick=togglePause;$('b-resume').onclick=togglePause;
$('b-gfx').onclick=function(){cycleQ();refreshPause();};$('b-set2').onclick=openSet;$('b-set').onclick=openSet;
$('b-cam').onclick=function(){MPX.tps();refreshPause();};$('b-fl').onclick=function(){if(MPX.fl)MPX.fl();};
$('b-quit').onclick=function(){toMenu('');};
$('mp-code').addEventListener('input',function(){this.value=this.value.toUpperCase();});
addEventListener('orientationchange',function(){setTimeout(function(){dispatchEvent(new Event('resize'));},350);});
if(/^#[A-Za-z0-9]{5}$/.test(location.hash)){$('mp-code').value=location.hash.slice(1).toUpperCase();show('join');}

// ===== ganchos usados pelo jogo =====
MPX.on=function(){return mp.active;};MPX.zm=zm;MPX.mp=mp;
MPX.toggle=togglePause;var specI=0;function specList(){var a=[];for(var id in mp.rp){var r=mp.rp[id];if(!r.dead&&r.init)a.push(r);}return a;}
MPX.respawn=function(){if(zm.on&&mp.active){specI++;return;}respawn(false);};
MPX.fire=function(w){if(!mp.active||!mp.started)return;netSend({t:'f',id:mp.myId,o:[r2(tv.x),r2(tv.y),r2(tv.z)],d:[r2(fw.x),r2(fw.y),r2(fw.z)],w:w});};
MPX.pvp=function(p,b){
  if(zm.on&&zomHit(p,b))return true;
  if(!mp.active||!mp.started||!mp.opts.pvp)return false;
  for(var id in mp.rp){var rp=mp.rp[id];if(rp.dead||rp.car)continue;
    if(Math.hypot(p.x-rp.x,p.z-rp.z)<.55&&p.y>rp.y&&p.y<rp.y+(rp.c?1.4:1.9)){netTo(id,{t:'h',to:id,dmg:b.d*10,hy:r2(p.y),from:mp.myId});return true;}}
  return false;
};
MPX.dead=function(){
  if(!mp.active)return;
  var by=(mp.lastBy&&Date.now()-mp.lastByT<8000)?mp.lastBy:null;mp.lastBy=null;
  netSend({t:'k',a:by,v:mp.myId});applyKill(by,mp.myId);
};
MPX.tick=function(dt,t){
  if(mp.active&&mp.started){
    mp.sendT-=dt;
    if(mp.sendT<=0){mp.sendT=.066;var c=myCar;netSend({t:'s',id:mp.myId,x:r2(P.x),y:r2(P.gy+py),z:r2(P.z),yw:r2(P.yaw),pt:r2(P.pitch),w:cw,pn:punchT>0?r2(1-punchT/PUNCH_DUR):-1,ps:pushT>0?r2(1-pushT/PUSH_DUR):-1,ph:punchHand,c:crouch?1:0,d:P.dead?1:0,dr:vm==='drive'?1:0,cx:r2(c.x),cz:r2(c.z),cy:r2(c.y),cr:r2(c.yaw)});}
    if(!mp.host){mp.pingT-=dt;if(mp.pingT<=0){mp.pingT=2;toHost({t:'ping',ts:Date.now()});}}
    if(P.dead){var s=Math.ceil(5-(Date.now()-deadAt)/1000);if(zm.on){var sl=specList();oversEl.textContent='👁 Espectando '+(sl.length?sl[specI%sl.length].nm:'ninguém')+' · toque para trocar · você volta na próxima onda';}else{oversEl.textContent='Renascendo em '+Math.max(0,s)+'s · toque para voltar já';if(s<=0)respawn(false);}overEl.style.background=zm.on?'transparent':'';}
    if(zm.on&&mp.host)zHostTick(dt);
  }
  for(var id in mp.rp)updRemote(mp.rp[id],dt);
  if(zm.on)for(var zi in zm.l)zAnim(zm.l[zi],dt,t);bileStep(dt);vomStep(dt);
  stepRb(dt);
  zm.ut-=dt;if(zm.ut<=0){zm.ut=.3;hudInfo();}extraTick(dt,t);
  if(feedL.length){var ch2=false;for(var i=feedL.length-1;i>=0;i--){feedL[i].t-=dt;if(feedL[i].t<=0){feedL.splice(i,1);ch2=true;}}if(ch2)renderFeed();}
  mp.fg-=dt;if(mp.fg<=0){mp.fg=1.2;flagShadows(scene);}
  if(paused){mp.pz-=dt;if(mp.pz<=0){mp.pz=.5;refreshPause();}}
};
gun.visible=false;

// ===== v3: pontos, drops, loja, configurações, HUD, lanterna, efeitos =====
var pts=0,pu={dmg:0,insta:0,perm:1},CBK=[],STM=[],stOn=false,nearStn=false;
zm.dr={};
var buyEl=$('buybtn'),shopEl=$('shop'),SET=$('set'),hmEl=$('hm'),cmpEl=$('cmpt'),mmc=$('mm'),mmx=mmc.getContext('2d');
var arD=document.createElement('div');arD.id='arbar';arD.innerHTML='<i></i>';var hpB=$('hpbar');hpB.parentNode.insertBefore(arD,hpB.nextSibling);var arEl=arD.firstChild;
function restoreCars(){if(CBK.length){cars.push.apply(cars,CBK);CBK.forEach(function(c){c.g.visible=true;});CBK=[];}}
function stationsOff(){STM.forEach(function(m){scene.remove(m);});STM=[];stOn=false;buyEl.style.display='none';nearStn=false;}
function zombieSetup(){
  pts=0;pu.dmg=0;pu.guard=0;pu.perm=1;
  if(zm.on){
    if(!CBK.length){CBK=cars.splice(0,cars.length);CBK.forEach(function(c){c.g.visible=false;});}
    if(!stOn){stOn=true;STN.forEach(function(s){var g=new THREE.Group(),b=new THREE.Mesh(new THREE.BoxGeometry(1.1,.9,.6),mat(0x2a2f36));b.position.y=.45;g.add(b);
      var tp=new THREE.Mesh(new THREE.BoxGeometry(1.1,.08,.6),new THREE.MeshBasicMaterial({color:0xffb300}));tp.position.y=.94;g.add(tp);var tg=mkTag('🛒 LOJA');tg.position.y=1.9;g.add(tg);g.position.set(s.x,s.y,s.z);scene.add(g);STM.push(g);});}
  }else{restoreCars();stationsOff();}
}
// drops
var DTY={ammo:{c:0x4aa3ff,l:'MUNIÇÃO',w:26},med:{c:0x4cd964,l:'KIT +20 HP',w:11},armor:{c:0xb0bccd,l:'COLETE +15',w:9},pts:{c:0xffd54a,l:'+80 PTS',w:22},fury:{c:0xff9800,l:'FÚRIA +30% (15s)',w:7,r:1},guard:{c:0x8e6bff,l:'ESCUDO −35% (15s)',w:4,r:1},bounty:{c:0xffffff,l:'TESOURO',w:2,r:2}};
function dropPick(){var tot=0,k;for(k in DTY)tot+=DTY[k].w;var r=Math.random()*tot;for(k in DTY){r-=DTY[k].w;if(r<=0)return k;}return 'ammo';}
function dropAt(x,z,k){if(Object.keys(zm.dr).length>=3)return;var id=zm.nid++;zm.dr[id]={id:id,t:k||dropPick(),x:x,z:z,age:0};}
function dropRoll(z){var base={w:.03,r:.07,x:.07,c:.05,s:.1,b:.6}[z.t]||.03;zm.pity=zm.pity||0;
  if(Math.random()<base+Math.min(.04,zm.pity*.004)){zm.pity=0;dropAt(z.x,z.z);if(z.t==='b')dropAt(z.x+1.3,z.z+.5);}else zm.pity++;}
function dRemove(id){var d=zm.dr[id];if(!d)return;if(d.m)scene.remove(d.m);delete zm.dr[id];}
function dropsClear(){if(!zm.dr)zm.dr={};for(var id in zm.dr)dRemove(id);zm.dr={};}
function dropAge(dt){for(var id in zm.dr){zm.dr[id].age+=dt;if(zm.dr[id].age>16)dRemove(id);}}
function drRecv(list){var seen={};list.forEach(function(e){seen[e[0]]=1;if(!zm.dr[e[0]])zm.dr[e[0]]={id:e[0],t:e[1],x:e[2],z:e[3],age:0};});for(var id in zm.dr)if(!seen[id])dRemove(id);}
function pickDrop(id,by){var d=zm.dr[id];if(!d)return;var k=d.t;dRemove(id);bcast({t:'fx',k:k,by:by});applyFx(k,by);}
function applyFx(k,by){
  var pn=(mp.players[by]||{n:'Alguém'}).n,T=DTY[k];if(!T)return;addFeed('✨ '+pn+' pegou '+T.l);
  if(by!==mp.myId)return;   // o efeito vale só para quem pegou
  var W=AM[cw];
  if(k==='ammo'||k==='bounty'){if(W&&W.mag)W.res=Math.min(W.mag*6,W.res+Math.ceil(W.mag*1));}
  if(k==='med'){P.hp=Math.min(100,P.hp+20);hudHp();}
  else if(k==='armor'){P.ar=Math.min(100,P.ar+15);hudHp();}
  else if(k==='pts')pts+=80;
  else if(k==='bounty')pts+=250;
  else if(k==='fury')pu.dmg=Date.now()+15000;
  else if(k==='guard')pu.guard=Date.now()+15000;
  toast('✨ '+T.l);
}
function zBoom(z){
  if(z.boom)return;z.boom=1;z.d=1;z.dt=0;z.hp=0;
  zTargets().forEach(function(t){var d=Math.hypot(t.x-z.x,t.z-z.z);if(d<5.5){zHurt(t,10*(1-d/5.5)+2);zBile(t,7);}});
  for(var q in zm.l){var o=zm.l[q];if(!o.d&&Math.hypot(o.x-z.x,o.z-z.z)<45){o.al=true;o.calm=false;}}
  netSend({t:'zx',x:z.x,z:z.z});boomFx(z.x,z.z);
}
function boomFx(x,z){var p=new THREE.Vector3(x,gh(x,z)+.8,z);spawnFx('spark',p,26,8,5,.6);spawnFx('smoke',p,12,3,1.5,1.2,1);sfx(.9);}
// loja
var SHOP=[['🔫 Munição cheia',550,function(){for(var k in AM)if(inv.indexOf(k)>=0){AM[k].cur=AM[k].mag;AM[k].res=AM[k].mag*4;}}],['❤️ Cura + colete',700,function(){P.hp=100;P.ar=100;P.hm=100;hudHp();}],['🩹 Kit médico',320,function(){kits++;hudHp();}],
['🎲 Arma aleatória',700,function(){var ks=Object.keys(WP).filter(function(k){return inv.indexOf(k)<0;});if(!ks.length)ks=Object.keys(WP);var k=ks[Math.random()*ks.length|0];if(inv.indexOf(k)<0){inv.push(k);AM[k].cur=AM[k].mag;AM[k].res=AM[k].mag*3;renderInv();equip(inv.length-1);}else AM[k].res=AM[k].mag*5;toast('🔫 '+WP[k].n);}],
['💥 Dano +10% (máx. +30%)',1200,function(){pu.perm=Math.min(1.3,Math.round((pu.perm+.1)*10)/10);}]];
function renderShop(){$('shop-pts').textContent='💰 '+pts+' pontos';var L=$('shop-list');L.innerHTML='';SHOP.forEach(function(it){var d=document.createElement('div');d.className='shi';d.innerHTML='<span>'+it[0]+'</span>';var b=document.createElement('button');b.textContent=it[1]+' pts';b.disabled=pts<it[1]||(it[0].indexOf('Dano')>=0&&pu.perm>=1.29);b.onclick=function(){if(pts<it[1])return;pts-=it[1];it[2]();renderShop();};d.appendChild(b);L.appendChild(d);});}
MPX.buy=function(){if(!zm.on||!nearStn||inMenu||P.dead)return;paused=true;shopEl.hidden=false;resetAll();for(var k in keys)keys[k]=0;renderShop();};
$('b-shop-x').onclick=function(){shopEl.hidden=true;paused=false;};
// ===== loja de armas (Ammu-Nation) =====
var gbtnEl=$('gbtn'),gshopEl=$('gshop'),wbox=$('wbox'),wnm=$('wname'),wam=$('wammo'),wic=$('wico'),cashEl=$('cash'),bHeal=document.querySelector('[data-act=heal]'),wLast='';
var WIC={knife:'🔪',bat:'🏏',sword:'⚔️',pan:'🍳'};
var WSH={ak:'AK-47',pist:'PISTOLA',smg:'SMG',shot:'ESCOPETA',snip:'SNIPER',lmg:'LMG',rev:'REVÓLVER',dmr:'DMR',knife:'FACA',bat:'TACO',sword:'ESPADA',pan:'PANELA'};
function svgW(b){return '<svg viewBox="0 0 60 26" fill="currentColor">'+b+'</svg>';}
var WSV={
 pist:svgW('<rect x="10" y="5" width="38" height="7" rx="1"/><path d="M14 12h12l-2 12h-8z"/>'),
 rev:svgW('<rect x="10" y="5" width="40" height="6" rx="1"/><circle cx="24" cy="10" r="5"/><path d="M14 12h10l-4 12h-9z"/>'),
 smg:svgW('<rect x="6" y="6" width="38" height="7"/><rect x="44" y="8" width="12" height="3"/><path d="M16 13h7v12h-7zM29 13h5l-1 7h-4z"/>'),
 shot:svgW('<rect x="14" y="6" width="44" height="4"/><rect x="14" y="11" width="30" height="3"/><path d="M2 7h12v11H2z"/><path d="M26 14h6l2 7h-6z"/>'),
 ak:svgW('<rect x="16" y="6" width="42" height="4"/><rect x="16" y="10" width="26" height="6"/><path d="M2 8h14v8H2z"/><path d="M26 16h8l4 9h-8z"/><path d="M18 16h6v6h-6z"/>'),
 dmr:svgW('<rect x="16" y="7" width="42" height="4"/><rect x="16" y="11" width="26" height="5"/><rect x="24" y="2" width="14" height="4" rx="1"/><path d="M2 8h14v8H2z"/><path d="M28 16h7l3 8h-7z"/>'),
 lmg:svgW('<rect x="12" y="7" width="46" height="5"/><rect x="20" y="12" width="20" height="10" rx="2"/><path d="M2 8h10v8H2z"/><rect x="52" y="12" width="2" height="9"/>'),
 snip:svgW('<rect x="2" y="10" width="56" height="3"/><rect x="20" y="3" width="18" height="5" rx="1"/><path d="M2 9h16v9H2z"/><path d="M28 13h6v9h-6z"/>')
};
function wal(){return zm.on?pts:cash;}
function gsPrice(p){return zm.on?Math.max(10,Math.round(p/20)*10):p;}
function money(n){return zm.on?(n+' pts'):('$'+n.toLocaleString('pt-BR'));}
function spend(n){if(wal()<n)return false;if(zm.on)pts-=n;else cash-=n;return true;}
var GST=[['pist','Pistola',250,'Leve e precisa'],['rev','Revólver',500,'Dano alto, 6 tiros'],['smg','Submetralhadora',800,'Cadência altíssima'],['shot','Escopeta',900,'Devastadora de perto'],['ak','AK-47',1500,'Rifle de assalto'],['dmr','Fuzil DMR',2200,'Longo alcance'],['lmg','Metralhadora',2800,'Pente de 60 balas'],['snip','Sniper',3500,'Tiro certeiro com mira']];
var GSM=[['pan','Panela',60],['bat','Taco',150],['knife','Faca',180],['sword','Espada',500]];
function gAddW(k){inv.push(k);AM[k].cur=AM[k].mag;AM[k].res=AM[k].mag*3;renderInv();equip(inv.length-1);toast('🔫 '+WP[k].n+' comprada!');}
function renderG(){
  var L=$('gs-list');L.innerHTML='';
  $('gs-wal').textContent=(zm.on?'💰 ':'💵 ')+money(wal());
  function head(t){var d=document.createElement('div');d.className='mphint gsh';d.textContent=t;L.appendChild(d);}
  function row(t,sub,price,fn,dis,btxt,own){
    var d=document.createElement('div');d.className='shi'+(own?' own':'');d.innerHTML='<span><b>'+t+'</b><br><small>'+sub+'</small></span>';
    var b=document.createElement('button');b.textContent=btxt+' '+money(price);b.disabled=dis||wal()<price;
    b.onclick=function(){if(!spend(price))return;fn();hudHp();renderG();};d.appendChild(b);L.appendChild(d);
  }
  head('ARMAS DE FOGO');
  GST.forEach(function(g){var k=g[0],p=gsPrice(g[2]),own=inv.indexOf(k)>=0,ap=gsPrice(Math.round(g[2]*.12/10)*10);
    if(own)row('✔ '+g[1],'Reabastecer munição (+3 pentes)',ap,function(){AM[k].res=Math.min(AM[k].mag*8,AM[k].res+AM[k].mag*3);toast('🔫 Munição de '+g[1]);},AM[k].res>=AM[k].mag*8,'Munição',1);
    else row(g[1],g[3],p,function(){gAddW(k);},false,'Comprar');});
  head('CORPO A CORPO');
  GSM.forEach(function(g){var k=g[0],own=inv.indexOf(k)>=0;row(own?'✔ '+WP[k].n:WP[k].n,own?'Já está na mochila':'Dano corpo a corpo',gsPrice(g[2]),function(){gAddW(k);},own,own?'Comprado':'Comprar',own);});
  head('EQUIPAMENTO');
  row('🛡 Colete','Armadura completa',gsPrice(300),function(){P.ar=100;toast('🛡 Colete equipado');},P.ar>=100,'Comprar');
  row('🩹 Kit médico','+1 kit na mochila',gsPrice(150),function(){kits++;toast('🩹 Kit médico');},false,'Comprar');
  row('❤️ Cura total','Vida em 100%',gsPrice(200),function(){P.hp=100;toast('❤️ Vida cheia');},P.hp>=100,'Curar');
}
MPX.gbuy=function(){if(!nearGun||inMenu||P.dead)return;paused=true;gshopEl.hidden=false;resetAll();for(var k in keys)keys[k]=0;renderG();};
$('b-gs-x').onclick=function(){gshopEl.hidden=true;paused=false;};
function hudW(){
  var k=cw,A=AM[k],W=WP[k];if(!A||!W)return;
  var mel=!!W.mel,s=k+'|'+(rl>0?1:0)+'|'+A.cur+'|'+A.res+'|'+kits+'|'+wal()+'|'+(zm.on?1:0)+'|'+(P.hp<100?1:0)+'|'+(vm==='drive'?1:0);
  if(s===wLast)return;wLast=s;
  wic.innerHTML=WSV[k]||WIC[k]||'🔫';wnm.textContent=WSH[k]||W.n.toUpperCase();
  wam.innerHTML=mel?'∞':(rl>0?'↻':A.cur+'<small>/'+A.res+'</small>');
  wam.classList.toggle('low',!mel&&rl===0&&A.cur<=Math.ceil(A.mag*.25));
  cashEl.textContent=zm.on?('💰 '+pts):('$'+cash.toLocaleString('pt-BR'));
  bHeal.innerHTML='🩹<br>×'+kits;bHeal.style.display=(kits>0&&P.hp<100&&vm!=='drive')?'flex':'none';
}
function hudInfo(){
  if(inMenu){zinfo.hidden=true;return;}
  zinfo.hidden=false;
  if(zm.on){var al=0;for(var q in zm.l)if(!zm.l[q].d)al++;
    var tx=zm.wave?'🧟 Onda '+zm.wave+' · '+zm.left+' restantes':'🧟 Preparem-se…';
    if(zm.cd>0&&al===0&&zm.wave)tx='⏳ Próxima onda em '+zm.cd+'s';
    tx+=' · 💰 '+pts+(pu.dmg>Date.now()?' · 🔥+30%':'')+(pu.guard>Date.now()?' · 🛡':'');zinfo.textContent=tx;}
  else zinfo.textContent='🚔 Ameaça '+Math.min(5,1+Math.floor(kills/4))+' · 💀 '+kills;
}
// efeitos
var FXP=[],FXG=new THREE.SphereGeometry(.07,5,4),FXM={blood:new THREE.MeshBasicMaterial({color:0x9b1111}),spark:new THREE.MeshBasicMaterial({color:0xffd27a}),dust:new THREE.MeshBasicMaterial({color:0xb9a98a}),smoke:new THREE.MeshBasicMaterial({color:0x8a8a8a})};
function spawnFx(k,p,n,spd,up,life,grow){n=Math.max(1,Math.round(n*ST.part));for(var i=0;i<n&&FXP.length<200;i++){var q=new THREE.Mesh(FXG,FXM[k]);q.position.copy(p);scene.add(q);FXP.push({m:q,vx:(Math.random()-.5)*spd,vy:Math.random()*up+(k==='smoke'?.5:0),vz:(Math.random()-.5)*spd,l:life*(.6+Math.random()*.4),L:life,g:k==='smoke'?-.5:9,gr:grow?1:0});}}
MPX.fx=function(h,p){if(h===3)spawnFx('blood',p,8,4,3,.7);else if(h===1){spawnFx('spark',p,5,5,4,.35);spawnFx('dust',p,4,2,1.5,.7,1);}else if(h===2)spawnFx('dust',p,5,2.5,1.5,.8,1);else if(h===4)spawnFx('smoke',p,2,.6,.6,.9,1);};
MPX.hm=function(h){if(h!==3&&h!==9)return;hmEl.classList.remove('on','k');void hmEl.offsetWidth;hmEl.classList.add('on');if(h===9)hmEl.classList.add('k');};
function stepFxP(dt){for(var i=FXP.length-1;i>=0;i--){var f=FXP[i],m=f.m;f.l-=dt;if(f.l<=0){scene.remove(m);FXP.splice(i,1);continue;}f.vy-=f.g*dt;m.position.x+=f.vx*dt;m.position.y+=f.vy*dt;m.position.z+=f.vz*dt;var u=f.l/f.L;m.scale.setScalar(Math.max(.05,f.gr?(1+(1-u)*3.5):u*1.2));}}
// lanterna
var fls=new THREE.SpotLight(0xfff2d0,0,38,.5,.55,1.2),flt=new THREE.Object3D(),flOn=false;fls.position.set(.12,-.1,0);flt.position.set(0,0,-5);cam.add(fls);cam.add(flt);fls.target=flt;
MPX.fl=function(){flOn=!flOn;fls.intensity=flOn?2.4:0;toast(flOn?'🔦 Lanterna ligada':'🔦 Lanterna desligada');};
// horário do dia + estrelas
var TODS=[{h:0x7cc8ff,t:0x1f6fe0,hi:.95,hc:0xcfe9ff,hg:0x3fae3a,si:1,sc:0xffe0a0,ex:1.3,sun:1},{h:0xe8a070,t:0x45558f,hi:.6,hc:0xffd2a8,hg:0x4a4a3c,si:.7,sc:0xff9a55,ex:1.2,sun:1},{h:0x0e1626,t:0x04070f,hi:.38,hc:0x3a5080,hg:0x1a2230,si:.22,sc:0x6f86c8,ex:1.35,sun:0}];
var stP=[],stars;for(var si2=0;si2<260;si2++){var sa=Math.random()*6.283,se=Math.random()*1.3+.1;stP.push(Math.cos(sa)*Math.cos(se)*150,Math.sin(se)*150,Math.sin(sa)*Math.cos(se)*150);}
var stG=new THREE.BufferGeometry();stG.setAttribute('position',new THREE.Float32BufferAttribute(stP,3));stars=new THREE.Points(stG,new THREE.PointsMaterial({color:0xffffff,size:1.8,sizeAttenuation:false,fog:false,depthWrite:false}));stars.renderOrder=-8;stars.visible=false;skyD.add(stars);
function applyTOD(){
  var T=TODS[ST.tod]||TODS[0],i,y;cH.setHex(T.h);cT.setHex(T.t);
  for(i=0;i<skyG.attributes.position.count;i++){y=skyG.attributes.position.getY(i)/160;cX.copy(cH).lerp(cT,Math.pow(Math.max(0,y),.6));skyC[i*3]=cX.r;skyC[i*3+1]=cX.g;skyC[i*3+2]=cX.b;}
  skyG.attributes.color.needsUpdate=true;hemi.color.setHex(T.hc);hemi.groundColor.setHex(T.hg);hemi.intensity=T.hi;sun.color.setHex(T.sc);sun.intensity=T.si;
  scene.fog.color.setHex(T.h);scene.background.setHex(T.h);R.toneMappingExposure=T.ex;sunD.visible=sunH.visible=!!T.sun;stars.visible=!T.sun;
}
// áudio ambiente
var ambG=null;
function ambient(t){
  if(!AC)return;
  if(!ambG){var n=AC.sampleRate*2,b=AC.createBuffer(1,n,AC.sampleRate),d=b.getChannelData(0),l=0,i;for(i=0;i<n;i++)d[i]=(l=l*.97+(Math.random()-.5)*.1);var s=AC.createBufferSource();s.buffer=b;s.loop=true;var f=AC.createBiquadFilter();f.type='lowpass';f.frequency.value=500;ambG=AC.createGain();ambG.gain.value=0;s.connect(f);f.connect(ambG);ambG.connect(AC.destination);s.start();}
  ambG.gain.value=ST.vamb*(.5+.3*Math.sin(t*.3))*(ST.tod===2?.9:.6);
}
// mini-mapa e bússola
function drawMM(){
  var W=184,cx=92,cy=92,sc=92/46,yw=P.yaw,co=Math.cos(yw),si=Math.sin(yw),i;
  function tp(x,z){var dx=x-P.x,dz=z-P.z;return [cx+(dx*co-dz*si)*sc,cy+(dx*si+dz*co)*sc];}
  function hx6(c){return '#'+('00000'+c.toString(16)).slice(-6);}
  mmx.clearRect(0,0,W,W);mmx.save();mmx.beginPath();mmx.arc(cx,cy,cx-1,0,6.283);mmx.clip();
  mmx.fillStyle='#86d36a';mmx.fillRect(0,0,W,W);
  var a,b;
  mmx.setTransform(sc*co,sc*si,-sc*si,sc*co,cx-sc*(co*P.x-si*P.z),cy-sc*(si*P.x+co*P.z));mmx.drawImage(SF.mm,-216,-312);mmx.setTransform(1,0,0,1,0,0);
  function rect(x,z,w,h,c){var ps=[tp(x-w/2,z-h/2),tp(x+w/2,z-h/2),tp(x+w/2,z+h/2),tp(x-w/2,z+h/2)];mmx.fillStyle=c;mmx.beginPath();mmx.moveTo(ps[0][0],ps[0][1]);for(var j=1;j<4;j++)mmx.lineTo(ps[j][0],ps[j][1]);mmx.closePath();mmx.fill();}
  HS.forEach(function(h){rect(h[0],h[1],h[2],h[3],hx6(h[5]));});TW.forEach(function(t){rect(t[0],t[1],t[2]*2,t[3]*2,'#6f8397');});
  SHOPS.forEach(function(s){rect(s.x,s.z,s.w,s.h,(GSHOP&&s.x===GSHOP.x&&s.z===GSHOP.z)?'#ff3b30':hx6(s.c));});
  function dot(x,z,c,r){var q=tp(x,z);mmx.fillStyle=c;mmx.beginPath();mmx.arc(q[0],q[1],r,0,6.283);mmx.fill();}
  rect(STA.x,STA.z,9,7,'#2f55c4');
  coins.forEach(function(c){dot(c.position.x,c.position.z,'#ffd600',3);});
  for(i=0;i<cars.length;i++)if(cars[i].pol&&!cars[i].dead)dot(cars[i].x,cars[i].z,'#2a7bff',3.2);
  if(zm.on)STN.forEach(function(s){dot(s.x,s.z,'#ffb300',5);});
  for(var d in zm.dr)dot(zm.dr[d].x,zm.dr[d].z,'#ffe14d',4);
  for(i=0;i<enemies.length;i++)if(!enemies[i].dead)dot(enemies[i].x,enemies[i].z,'#ff3b30',3.5);
  for(var z in zm.l){var zz=zm.l[z];if(!zz.d)dot(zz.x,zz.z,({r:'#4aa3ff',x:'#e6e04a',b:'#ff3b30',c:'#c77dff',s:'#ff7ad9'}[zz.t]||'#7bd34a'),zz.t==='b'?6:(zz.t==='w'?3:4.5));}
  for(var r in mp.rp)dot(mp.rp[r].x,mp.rp[r].z,'#4aa3ff',4.5);
  // ícone da loja de armas (fica na borda do radar quando está longe)
  if(GSHOP){var gq2=tp(GSHOP.x,GSHOP.z),gdx=gq2[0]-cx,gdy=gq2[1]-cy,gd=Math.hypot(gdx,gdy),gx2=gq2[0],gy2=gq2[1];
    if(gd>76){gx2=cx+gdx/gd*76;gy2=cy+gdy/gd*76;}
    mmx.lineWidth=2.5;mmx.strokeStyle='#fff';mmx.fillStyle='#e8212b';mmx.beginPath();mmx.arc(gx2,gy2,10,0,6.283);mmx.fill();mmx.stroke();
    mmx.fillStyle='#fff';mmx.fillRect(gx2-6,gy2-4,12,4);mmx.fillRect(gx2-5,gy2,4,6);mmx.fillRect(gx2-1,gy2,3,2);}
  mmx.fillStyle='#fff';mmx.strokeStyle='#111';mmx.lineWidth=1.5;mmx.beginPath();mmx.moveTo(cx,cy-8);mmx.lineTo(cx-6,cy+6);mmx.lineTo(cx+6,cy+6);mmx.closePath();mmx.fill();mmx.stroke();
  mmx.restore();
  var hd=((-yw*180/Math.PI)%360+360)%360,dirs=['N','NE','L','SE','S','SO','O','NO'];cmpEl.textContent=dirs[Math.round(hd/45)%8]+' '+('00'+Math.round(hd)).slice(-3)+'°';
}
var mmT=0,lastYaw=0,sway=0;
var swT=0;
// ===== SOCO do CJ (ação própria, não é mais item): jab/direto alternados =====
var punchT=0,punchHand=0,punchCD=0,punchHit=false,PUNCH_DUR=.46;
var fvm=new THREE.Group();(function(){var sk=new THREE.MeshLambertMaterial({color:0xb98a63}),sl=new THREE.MeshLambertMaterial({color:0x2a2d33}),f=new THREE.Mesh(new THREE.BoxGeometry(.11,.1,.15),sk),a=new THREE.Mesh(new THREE.BoxGeometry(.09,.09,.5),sl);a.position.z=.32;fvm.add(f);fvm.add(a);fvm.visible=false;cam.add(fvm);})();
function doPunch(){
  if(P.dead||vm!=='foot'||inMenu||paused||punchT>0||punchCD>0)return;
  punchT=PUNCH_DUR;punchCD=PUNCH_DUR*.92;punchHit=false;
}
function punchTick(dt){
  if(punchCD>0)punchCD-=dt;
  if(punchT>0&&(P.dead||vm!=='foot'))punchT=0;
  if(punchT>0){
    punchT-=dt;var pr=1-Math.max(0,punchT)/PUNCH_DUR;
    if(!punchHit&&pr>=.3){punchHit=true;sfx(.25);meleeHit(1.5,.8*pu.perm);}
    if(punchT<=0){punchT=0;punchHand^=1;}
  }
}
// ===== EMPURRÃO (só modo zumbi): as duas mãos afastam os zumbis da frente =====
var pushT=0,pushCD=0,pushHit=false,PUSH_DUR=.5,pushBtn=null;
var fpush=new THREE.Group();(function(){var sk=new THREE.MeshLambertMaterial({color:0xb98a63}),sl=new THREE.MeshLambertMaterial({color:0x2a2d33});[-1,1].forEach(function(sg){var f=new THREE.Mesh(new THREE.BoxGeometry(.13,.11,.16),sk),a=new THREE.Mesh(new THREE.BoxGeometry(.09,.09,.5),sl);a.position.z=.32;f.add(a);f.userData.s=sg;fpush.add(f);});fpush.visible=false;cam.add(fpush);})();
function doPush(){
  if(!zm.on||P.dead||vm!=='foot'||inMenu||paused||pushT>0||pushCD>0)return;
  pushT=PUSH_DUR;pushCD=1.05;pushHit=false;
}
function pushTick(dt){
  if(pushCD>0)pushCD-=dt;
  if(pushT>0&&(P.dead||vm!=='foot'||!zm.on))pushT=0;
  if(pushT>0){
    pushT-=dt;var pr=1-Math.max(0,pushT)/PUSH_DUR;
    if(!pushHit&&pr>=.4){pushHit=true;sfx(.3);var fx=-Math.sin(P.yaw),fz=-Math.cos(P.yaw);
      spawnFx('dust',new THREE.Vector3(P.x+fx*.9,P.gy+1.1,P.z+fz*.9),6,2.5,1.5,.6,1);
      if(mp.host)zPushAt(P.x,P.z,P.yaw);else toHost({t:'zq',x:r2(P.x),z:r2(P.z),yw:r2(P.yaw)});}
    if(pushT<=0)pushT=0;
  }
  if(!pushBtn)pushBtn=document.querySelector('[data-act=push]');if(pushBtn)pushBtn.style.opacity=pushCD>0?.45:1;
}
MPX.melee=function(){var W=WP[cw];swT=.28;sfx(.3);meleeHit(W.rng,W.dmg*pu.perm);};
function meleeHit(rng,dmg){
  var fx=-Math.sin(P.yaw),fz=-Math.cos(P.yaw),i,d,dx,dz,hp=new THREE.Vector3(),dirV=new THREE.Vector3(fx,0,fz);
  for(i=0;i<enemies.length;i++){var en=enemies[i];if(en.dead||en.hp<=0)continue;dx=en.x-P.x;dz=en.z-P.z;d=Math.hypot(dx,dz)||1;if(d<rng+.4&&(dx*fx+dz*fz)/d>.3){hitEnemy(en,dmg,dirV,P.gy+1.1);hp.set(en.x,P.gy+1.1,en.z);MPX.fx(3,hp);MPX.hm(3);}}
  if(zm.on)for(var id in zm.l){var z=zm.l[id];if(z.d)continue;var T=ZT[z.t]||ZT.w;dx=z.x-P.x;dz=z.z-P.z;d=Math.hypot(dx,dz)||1;
    if(d<rng+.4*T.sc&&(dx*fx+dz*fz)/d>.3){var dm=dmg*(pu.dmg>Date.now()?1.3:1);pts+=10;if(mp.host)zDamage(id,dm,'H',false);else toHost({t:'zd',id:+id,dmg:dm,h:0});hp.set(z.x,P.gy+1.1,z.z);MPX.fx(3,hp);MPX.hm(3);}}
  if(mp.active&&mp.opts.pvp)for(var rid in mp.rp){var rp=mp.rp[rid];if(rp.dead||rp.car)continue;dx=rp.x-P.x;dz=rp.z-P.z;d=Math.hypot(dx,dz)||1;if(d<rng+.4&&(dx*fx+dz*fz)/d>.3){netTo(rid,{t:'h',to:rid,dmg:dmg*9,hy:r2(P.gy+1.1),from:mp.myId});MPX.hm(3);}}
};
function extraTick(dt,t){
  punchTick(dt);pushTick(dt);document.body.classList.toggle('zmode',!!zm.on&&!inMenu);
  document.body.classList.toggle('low',P.hp<30&&!P.dead&&!inMenu);
  document.body.classList.toggle('drv',vm==='drive');
  var fl2=vm==='drive'?'FREIO':'FOGO';if(fireEl.textContent!==fl2)fireEl.textContent=fl2;
  var ng=false;if(GSHOP&&!paused&&!P.dead&&vm==='foot')ng=Math.abs(P.x-GSHOP.x)<GSHOP.hx&&Math.abs(P.z-GSHOP.z)<GSHOP.hz&&Math.abs(P.gy-GSHOP.y)<2.5;
  nearGun=ng;gbtnEl.style.display=ng?'block':'none';
  hudW();
  if(swT>0&&vm==='foot'&&gun.visible){swT-=dt;var su=Math.sin((1-Math.max(0,swT)/.28)*Math.PI);gun.rotation.x+=-su*1.3;gun.position.z+=-su*.16;gun.rotation.z+=su*.4;}
  if(punchT>0&&vm==='foot'&&gun.visible){
    var pq=1-punchT/PUNCH_DUR,pe=pq<.2?-.4*pq/.2:(pq<.42?-.4+1.4*(pq-.2)/.22:(pq<.58?1:1-(pq-.58)/.42)),sgn=punchHand?-1:1,pp2=Math.max(0,pe);
    gun.position.y-=.3*Math.sin(Math.min(1,pq*1.6)*Math.PI*.5);gun.rotation.x+=.5;
    fvm.visible=true;fvm.position.set(sgn*(.2-.12*pp2),-.2+.06*pp2,-.32-.5*Math.max(-.2,pe));fvm.rotation.set(0,-sgn*.15,0);
  }else fvm.visible=false;
  if(pushT>0&&vm==='foot'&&gun.visible){var q2=1-pushT/PUSH_DUR,e2=q2<.25?-.35*q2/.25:(q2<.5?-.35+1.35*(q2-.25)/.25:(q2<.68?1:1-(q2-.68)/.32)),e3=Math.max(0,e2);
    gun.position.y-=.35*Math.sin(Math.min(1,q2*1.8)*Math.PI*.5);gun.rotation.x+=.5;
    fpush.visible=true;fpush.children.forEach(function(h){h.position.set(h.userData.s*(.2-.07*e3),-.16+.1*e3,-.28-.55*Math.max(-.2,e2));h.rotation.set(0,-h.userData.s*.1,0);});
  }else fpush.visible=false;
  arEl.style.width=Math.max(0,Math.min(100,P.ar))+'%';
  mmT-=dt;if(mmT<=0){mmT=.1;drawMM();}
  stepFxP(dt);ambient(t);
  // drops: malha + coleta
  for(var id in zm.dr){var d=zm.dr[id];
    if(!d.m){var T=DTY[d.t]||DTY.ammo,g=new THREE.Group(),bm=new THREE.Mesh(new THREE.OctahedronGeometry(T.r?.42:.34),new THREE.MeshBasicMaterial({color:T.c}));g.add(bm);
      var hl=new THREE.Mesh(new THREE.CylinderGeometry(.5,.5,2,10,1,true),new THREE.MeshBasicMaterial({color:T.c,transparent:true,opacity:.22,blending:THREE.AdditiveBlending,depthWrite:false,side:THREE.DoubleSide}));hl.position.y=.2;g.add(hl);
      var tg=mkTag(T.l);tg.position.y=1.3;g.add(tg);d.m=g;d.bm=bm;scene.add(g);}
    d.bm.rotation.y+=dt*2;d.m.visible=d.age<11||((t*8|0)%2===0);d.m.position.set(d.x,gh(d.x,d.z)+.9+Math.sin(t*3+d.id)*.12,d.z);
    if(!P.dead&&!d.req&&Math.hypot(P.x-d.x,P.z-d.z)<1.7){d.req=1;if(mp.host)pickDrop(id,'H');else toHost({t:'pk',id:+id});}
  }
  // loja
  if(zm.on&&!paused&&!P.dead){var ns=false;for(var i=0;i<STN.length;i++)if(Math.hypot(P.x-STN[i].x,P.z-STN[i].z)<3.2&&Math.abs(P.gy-STN[i].y)<2)ns=true;nearStn=ns;buyEl.style.display=ns?'block':'none';}else if(buyEl.style.display!=='none'&&!zm.on){buyEl.style.display='none';}
  // viewmodel: inércia e recarga
  if(vm==='foot'&&gun.visible){var yv=P.yaw-lastYaw;sway+=(Math.max(-.12,Math.min(.12,yv*-5))-sway)*Math.min(1,dt*10);gun.rotation.y+=sway*(1-ads);gun.position.x+=sway*.12*(1-ads);if(rl>0){gun.rotation.z=-rd*.5;gun.position.x+=rd*.05;}else gun.rotation.z=0;}
  lastYaw=P.yaw;
}
// configurações
(function(){
  function srow(k,l,mn,mx,st){return '<div class="srow"><div class="sv"><span>'+l+'</span><span id="sv-'+k+'"></span></div><input type="range" data-k="'+k+'" min="'+mn+'" max="'+mx+'" step="'+st+'"></div>';}
  function sseg(k,l,o){return '<div class="srow"><span>'+l+'</span><div class="seg" data-k="'+k+'">'+o.map(function(x){return '<button data-v="'+x[0]+'">'+x[1]+'</button>';}).join('')+'</div></div>';}
  $('set-body').innerHTML='<div class="mphint">GRÁFICOS</div>'+srow('pr','Resolução (pixelRatio)',.5,2,.25)+sseg('sh','Sombras',[[-1,'Auto'],[0,'Off'],[1,'Média'],[2,'Alta']])+srow('fog','Distância de visão / neblina',40,140,10)+srow('part','Partículas e efeitos',.2,1,.1)+sseg('tod','Horário',[[0,'☀️ Dia'],[1,'🌇 Tarde'],[2,'🌙 Noite']])+
   '<div class="mphint">CONTROLES</div>'+srow('sens','Sensibilidade da câmera',.4,2,.1)+srow('sensA','Sensibilidade na mira',.3,1.5,.1)+srow('fov','Campo de visão (FOV)',60,100,2)+sseg('auto','Tiro (mobile)',[[0,'Automático'],[1,'Manual']])+
   '<div class="mphint">ÁUDIO</div>'+srow('vsfx','Volume de efeitos/tiros',0,1,.05)+srow('vamb','Som ambiente',0,1,.05);
  var disp={pr:function(v){return (+v).toFixed(2)+'x';},fog:function(v){return v+' m';},part:function(v){return Math.round(v*100)+'%';},sens:function(v){return (+v).toFixed(1);},sensA:function(v){return (+v).toFixed(1);},fov:function(v){return v+'°';},vsfx:function(v){return Math.round(v*100)+'%';},vamb:function(v){return Math.round(v*100)+'%';}};
  function refresh(){
    [].forEach.call(SET.querySelectorAll('input[type=range]'),function(r){var k=r.dataset.k,v=k==='pr'?(ST.pr||Math.min(devicePixelRatio||1,2)):k==='fog'?(ST.fog||90):ST[k];r.value=v;$('sv-'+k).textContent=disp[k](v);});
    [].forEach.call(SET.querySelectorAll('.seg'),function(s){[].forEach.call(s.children,function(b){b.classList.toggle('on',+b.dataset.v===ST[s.dataset.k]);});});
  }
  function save(){try{localStorage.setItem('m3dset',JSON.stringify(ST));}catch(e){}}
  function apply(){applyQ();applyTOD();}
  SET.addEventListener('input',function(e){var r=e.target;if(r.type!=='range')return;ST[r.dataset.k]=+r.value;$('sv-'+r.dataset.k).textContent=disp[r.dataset.k](r.value);save();});
  SET.addEventListener('change',function(e){if(e.target.type==='range')apply();});
  SET.addEventListener('click',function(e){var b=e.target.closest('button');if(!b||!b.dataset.v)return;var s=b.parentNode;if(!s.dataset.k)return;ST[s.dataset.k]=+b.dataset.v;save();apply();refresh();});
  window.openSet=function(){refresh();SET.hidden=false;};
  $('b-set-x').onclick=function(){SET.hidden=true;};
})();
function openSet(){window.openSet();}
applyTOD();applyQ();
MPX.shadowQ();flagShadows(scene);
})();

// ===================== OTIMIZAÇÃO =====================
var CULL=[],CULLS=[],culledFlag=false,sFlip=0,dynA=0,dynN=0;SF.tiles.forEach(function(t){CULL.push(t);});
function sTick(){if(R.shadowMap.enabled){sFlip^=1;R.shadowMap.needsUpdate=!!sFlip;}}
function adaptRes(rd){
  if(ST.pr||inMenu||paused){dynA=dynN=0;return;}
  dynA+=Math.min(rd,.1);dynN++;
  if(dynA<2)return;
  var avg=dynA/dynN,nd=DYN;dynA=dynN=0;
  if(avg>1/40)nd=Math.max(.65,DYN-.1);else if(avg<1/55)nd=Math.min(1,DYN+.05);
  nd=Math.round(nd*100)/100;
  if(nd!==DYN){DYN=nd;R.setPixelRatio(Math.min(devicePixelRatio||1,[1,1.5,2][gq])*DYN);R.setSize(innerWidth,innerHeight);}
}
// funde a geometria estática do mapa em "chunks" (poucos draw calls) e permite culling por distância
(function(){
  var skip=new Set(),i;
  [skyD,cam,sun,sun.target,hemi,flareL].forEach(function(o){skip.add(o);});
  peds.forEach(function(p){skip.add(p.g);});coins.forEach(function(c){skip.add(c);});
  wps.forEach(function(w){skip.add(w.h);});pk.forEach(function(q){skip.add(q.h);});
  cars.forEach(function(c){skip.add(c.g);});enemies.forEach(function(e){skip.add(e.g);});
  scene.updateMatrixWorld(true);
  var tops=scene.children.slice(),buckets={},toRemove=[];
  function mergeable(m){
    if(!m.isMesh||m.isSkinnedMesh||!m.visible||m.userData.nomerge)return false;
    var mt=m.material,g=m.geometry;
    if(!mt||Array.isArray(mt)||mt.transparent||mt.vertexColors)return false;
    if(!(mt.isMeshLambertMaterial||mt.isMeshBasicMaterial))return false;
    if(!g||!g.attributes||!g.attributes.position||g.attributes.position.isInterleavedBufferAttribute||g.attributes.position.itemSize!==3)return false;
    if(m.matrixWorld.determinant()<0)return false;
    if(!g.boundingSphere)g.computeBoundingSphere();
    return g.boundingSphere.radius*m.matrixWorld.getMaxScaleOnAxis()<16;
  }
  tops.forEach(function(ch){
    if(skip.has(ch)||ch.isLight)return;
    ch.traverse(function(m){
      if(!mergeable(m))return;
      var g=m.geometry,mt=m.material;
      if(!g.attributes.normal)g.computeVertexNormals();
      var c=g.boundingSphere.center.clone().applyMatrix4(m.matrixWorld);
      var key=[mt.type,mt.color.getHex(),mt.map?mt.map.uuid:0,mt.side,mt.polygonOffset?mt.polygonOffsetFactor+':'+mt.polygonOffsetUnits:0,mt.emissive?mt.emissive.getHex():0,mt.opacity,mt.alphaTest,mt.fog,Math.floor(c.x/32),Math.floor(c.z/32),c.y>20?1:0].join('|');
      var b=buckets[key]||(buckets[key]={mat:mt,items:[]});
      b.items.push({g:g,e:m.matrixWorld.elements.slice(),n:new THREE.Matrix3().getNormalMatrix(m.matrixWorld).elements.slice()});
      toRemove.push(m);
    });
  });
  for(var k in buckets){
    var b=buckets[k],n=0;
    b.items.forEach(function(it){n+=it.g.index?it.g.index.count:it.g.attributes.position.count;});
    var Pp=new Float32Array(n*3),Nn=new Float32Array(n*3),Uu=new Float32Array(n*2),o=0;
    b.items.forEach(function(it){
      var g=it.g,pa=g.attributes.position.array,na=g.attributes.normal.array,ua=g.attributes.uv?g.attributes.uv.array:null,ix=g.index?g.index.array:null,cnt=ix?ix.length:g.attributes.position.count,e=it.e,nm=it.n;
      for(var q=0;q<cnt;q++){
        var v=ix?ix[q]:q,v3=v*3,x=pa[v3],y=pa[v3+1],z=pa[v3+2],nx=na[v3],ny=na[v3+1],nz=na[v3+2],o3=o*3;
        Pp[o3]=e[0]*x+e[4]*y+e[8]*z+e[12];Pp[o3+1]=e[1]*x+e[5]*y+e[9]*z+e[13];Pp[o3+2]=e[2]*x+e[6]*y+e[10]*z+e[14];
        var ax=nm[0]*nx+nm[3]*ny+nm[6]*nz,ay=nm[1]*nx+nm[4]*ny+nm[7]*nz,az=nm[2]*nx+nm[5]*ny+nm[8]*nz,l=Math.sqrt(ax*ax+ay*ay+az*az)||1;
        Nn[o3]=ax/l;Nn[o3+1]=ay/l;Nn[o3+2]=az/l;
        if(ua){Uu[o*2]=ua[v*2];Uu[o*2+1]=ua[v*2+1];}
        o++;
      }
    });
    var bg=new THREE.BufferGeometry();
    bg.setAttribute('position',new THREE.BufferAttribute(Pp,3));bg.setAttribute('normal',new THREE.BufferAttribute(Nn,3));bg.setAttribute('uv',new THREE.BufferAttribute(Uu,2));
    bg.computeBoundingSphere();
    var me=new THREE.Mesh(bg,b.mat);scene.add(me);
    CULL.push({m:me,x:bg.boundingSphere.center.x,y:bg.boundingSphere.center.y,z:bg.boundingSphere.center.z,r:bg.boundingSphere.radius});
  }
  toRemove.forEach(function(m){if(m.parent)m.parent.remove(m);});
  tops.forEach(function(ch){if(!skip.has(ch)&&ch.isGroup&&ch.children.length===0)scene.remove(ch);});
  scene.children.forEach(function(o){if(o.isSprite)CULLS.push({m:o,x:o.position.x,y:o.position.y+1,z:o.position.z,r:Math.max(o.scale.x,o.scale.y)*.9+.5});});
})();
function uncull(){
  if(!culledFlag)return;culledFlag=false;var i;
  for(i=0;i<CULL.length;i++)CULL[i].m.visible=true;
  for(i=0;i<CULLS.length;i++)CULLS[i].m.visible=true;
  for(i=0;i<enemies.length;i++)enemies[i].g.visible=true;
  for(i=0;i<peds.length;i++)peds[i].g.visible=true;
  for(i=0;i<cars.length;i++)cars[i].g.visible=true;
  for(i=0;i<wps.length;i++)if(!(wps[i].rs>0))wps[i].h.visible=true;
}
function cullStep(){
  if(inMenu)return;
  var zm=MPX.zm,mp=MPX.mp;
  cam.updateMatrixWorld();
  var E=cam.matrixWorld.elements,cx=E[12],cy=E[13],cz=E[14],fx=-E[8],fy=-E[9],fz=-E[10],lim=scene.fog.far+12,i,o,v;
  culledFlag=true;
  for(i=0;i<CULL.length;i++){o=CULL[i];v=((o.x-cx)*fx+(o.y-cy)*fy+(o.z-cz)*fz-o.r)<=lim;if(o.m.visible!==v)o.m.visible=v;}
  for(i=0;i<CULLS.length;i++){o=CULLS[i];v=((o.x-cx)*fx+(o.y-cy)*fy+(o.z-cz)*fz-o.r)<=lim;if(o.m.visible!==v)o.m.visible=v;}
  var L=lim+4;
  for(i=0;i<enemies.length;i++){var e=enemies[i],g=e.g;
    if(e.dead||e.rm){if(!g.visible)g.visible=true;continue;}
    v=((e.x-cx)*fx+(g.position.y+1-cy)*fy+(e.z-cz)*fz-2)<=L;if(g.visible!==v)g.visible=v;}
  for(i=0;i<peds.length;i++){var pg=peds[i].g;v=((pg.position.x-cx)*fx+(pg.position.y+1-cy)*fy+(pg.position.z-cz)*fz-2)<=L;if(pg.visible!==v)pg.visible=v;}
  for(i=0;i<cars.length;i++){var cg=cars[i].g;v=((cg.position.x-cx)*fx+(cg.position.y-cy)*fy+(cg.position.z-cz)*fz-5)<=L;if(cg.visible!==v)cg.visible=v;}
  for(i=0;i<wps.length;i++){var w=wps[i];if(w.rs>0)continue;v=((w.x-cx)*fx+(w.y-cy)*fy+(w.z-cz)*fz-2)<=L;if(w.h.visible!==v)w.h.visible=v;}
  if(zm.on){
    for(var zi in zm.l){var zz=zm.l[zi];if(!zz.root)continue;v=((zz.x-cx)*fx+(zz.root.position.y+1-cy)*fy+(zz.z-cz)*fz-2)<=L;if(zz.root.visible!==v)zz.root.visible=v;}
  }
  for(var ri in mp.rp){var rr=mp.rp[ri];if(!rr.root)continue;v=((rr.x-cx)*fx+(rr.y+1-cy)*fy+(rr.z-cz)*fz-2)<=L;if(rr.root.visible!==v)rr.root.visible=v;}
}

loop();
})();
