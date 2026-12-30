// WaterDetector | Sensor ESP32-C3 | tweekleurig deksel, maten in mm
// Kies 'voorbeeld' voor het bovenaanzicht in kleur met F5.
// Exporteer 'blauw' en 'wit' elk met F6 naar STL en laad ze samen
// als onderdelen van één object. De buitenkant ligt dan op het bed.

onderdeel = "voorbeeld"; // [voorbeeld,blauw,wit]
// Kies een veelvoud van de laaghoogte. Standaard 4 lagen van 0,20 mm.
wit_dikte = 0.8; // [0.4:0.2:1.6]

/* [Hidden] */
L=116; B=78; D=4;
p=6.5; rad=6; wand=2.5;
eps=0.05; m3_door=3.6;
$fn=80;
assert(wit_dikte>0 && wit_dikte<D, "Ongeldige dikte voor het symbool.");

module beeld(z,h){
  translate([L/2,0,z]) mirror([0,1,0]) linear_extrude(h) symbool();
}
module rr2(l,b,r) {
  offset(r=r,$fn=72) square([l-2*r,b-2*r],center=true);
}
module rr(x,y,z,l,b,h,r) {
  translate([x,y,z]) linear_extrude(h) rr2(l,b,r);
}
module gat(x,y,z,d,h) { translate([x,y,z]) cylinder(d=d,h=h); }
module mantel(h,c1,c2) {
  hull(){
    rr(L/2,0,0,L-2*c1,B-2*c1,0.02,rad-c1);
    rr(L/2,0,c1,L,B,h-c1-c2,rad);
    rr(L/2,0,h-0.02,L-2*c2,B-2*c2,0.02,rad-c2);
  }
}
module spoor(a,b,r=0.66) {
  hull(){translate(a) circle(r=r,$fn=26);translate(b) circle(r=r,$fn=26);}
}
module symbool(){
  // Het oorspronkelijke waterpeilsymbool van V3.
  difference(){
    hull(){translate([0,3.7]) circle(4.5);translate([0,10.5]) circle(0.7);}
    hull(){translate([0,3.7]) circle(3.1);translate([0,8.2]) circle(0.15);}
  }
  for(h=[-4,-8]) for(i=[-10:9])
    spoor([i,h+0.8*sin(36*i)],[i+1,h+0.8*sin(36*(i+1))]);
}
// Deksel in printrichting. Vier korte pasranden, 0,35 mm vrij per zijde.
module deksel(){
  difference(){
    union(){
      mantel(D,0.85,0.4);
      for(s=[1,-1]) {
        rr(L/2,s*(B/2-wand-1.15),D-eps,L-32,1.6,1.8+eps,0.65);
        rr(L/2+s*(L/2-wand-1.15),0,D-eps,1.6,B-32,1.8+eps,0.65);
      }
    }
    for(x=[p,L-p],y=[-B/2+p,B/2-p]){
      gat(x,y,-eps,m3_door,D+2*eps);
      gat(x,y,-eps,6.8,1.8+eps);
    }
    beeld(-eps,wit_dikte+eps);
  }
}

module blauw(){color("#1457C9") deksel();}
module wit(){color("#FFFFFF") beeld(0,wit_dikte);}

if(onderdeel=="blauw") blauw();
else if(onderdeel=="wit") wit();
else translate([0,0,D+1.8]) rotate([180,0,0]){
  blauw();
  wit();
}
