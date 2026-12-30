// WaterDetector | Sensor ESP32-C3 | parametrische wandbehuizing | mm | OpenSCAD 2021.01+
// Kies een onderdeel in de Customizer. F6, daarna exporteren als STL.
// V3 na de pastest. Buitenvorm, deksel, kabeldoorvoer, klem en PCB-positie zijn gelijk aan V2.
// De step-up rust op twee randrails. Onder de trimmer blijft de bodem vrij in beide richtingen.
// Alle acht insertboringen hebben in het model een diameter van 4,00 mm en zijn 7 mm diep.
// Bij een andere kabelmaat controleer je de lengte van de klemschroeven.
// De console toont de klemdikte. Voorzie ca. 5 mm extra voor de M3-insert.
// In de stand 'montage' dienen de gekleurde blokken alleen als pasmodel.

/* [Uitvoer] */
onderdeel = "bak"; // [printset,bak,deksel,klem,proef_usb,proef_kabel,proef_boost,proef_pcb,proef_inserts,montage]
embleem = true;

/* [Sensorkabel] */
// Gemeten buitendiameter van de mantel
kabel_d = 7.2; // [7:0.1:12]
// Extra diameter voor de doorvoer in de eindwand
doorvoer_speling = 0.7; // [0.6:0.1:2.5]
// Printcompensatie boven op de speling. Totale diameter, geen straal.
doorvoer_correctie = 0.3; // [0:0.05:0.6]
// Totale correctie van de twee open klemgroeven samen.
groef_correctie = 0.1; // [0:0.05:0.5]
// Max. verkleining van de verticale diameter bij volledig gesloten klem.
// Kies 0 voor een kwetsbare mantel. Houd een evt. luchtbuis open.
indrukking = 0.2; // [0:0.05:0.5]
klem_breedte = 14; // [12:1:18]

/* [ESP32-C3 en USB-C] */
// ESP-print, langste zijde in de richting van USB naar kabel.
esp_l = 22.8; // [20:0.1:38]
esp_b = 18.2; // [16:0.1:28]
// Totale extra ruimte
esp_extra_l = 0.2; // [0.0:0.1:2.5]
esp_extra_b = 1.0; // [0.6:0.1:2.5]
esp_steun_b = 12; // [9:0.5:15]
// Hoogte vanaf de binnenbodem. Pedaal = 6.
esp_steun_h = 6; // [5:0.1:10]
// Afstand vanaf de binnenwand tot het hart van de binddoorgang
esp_band_x = 9.5; // [5.5:0.5:16]
// Hart van USB boven het draagvlak van de print
usb_dz = 3.5; // [2.4:0.1:5]
usb_dy = 0; // [-2:0.1:2]
usb_b = 10.0; // [9.4:0.1:12]
usb_h = 4.0; // [3.5:0.1:6]
// Uitsparing voor de kunststof greep van de stekker
stekker_b = 14.5; // [12:0.5:18]
stekker_h = 8; // [6:0.5:10]
stekker_diepte = 1.5; // [0:0.1:1.9]

/* [Step-upmodule] */
// Pas aan volgens de eigen print inclusief eventuele uitstekende delen
boost_l = 37.5; // [28:0.5:55]
boost_b = 18; // [14:0.5:30]
boost_h = 14; // [9:0.5:24]
// Totale extra ruimte voor de print, over beide kanten samen
boost_extra_l = 0.5; // [0.0:0.1:5]
boost_extra_b = 0.2; // [0.0:0.1:4]
// Breedte van de steun onder elke lange rand van de gecentreerde print.
// Bij 1,5 mm per rand en een print van 18 mm blijft 15 mm vrij voor de pootjes.
boost_rand = 1.5; // [1.0:0.1:3.0]

/* [uPesy Mini - twee centrale gaten] */
// Maten uit het oude STEP-bestand upesy_protoboard_mini.step (foto met gaten ter hoogte van rijen 3 en 15).
pcb_l = 51.054;
pcb_b = 38.354;
pcb_hart = 30.48; // [25:0.01:42]
// Positie van het midden van het gatenpaar t.o.v. het printmidden
pcb_dx = 0; // [-4:0.1:4]
pcb_dy = 0; // [-6:0.1:6]
pcb_steun_h = 7.5; // [7:0.5:11]

/* [Inserts en schroeven] */
// Standaard ruthex RX-M3x5.7. Gatdiameter in het model.
insert_d = 4.0; // [3.6:0.05:4.8]
// Geen compensatie op de insertboring. De correctie voor de kabeldoorvoer staat hier los van.
insert_correctie = 0.00; // [0:0.05:0.45]
insert_diepte = 7; // [6:0.25:8]
m3_door = 3.6; // [3.2:0.1:3.8]
muurgat = 4.8; // [4:0.1:5.5]

/* [Hidden] */
$fn=80;
eps=0.05;
wand=2.5; bodem=2.5; rad=6;
esp_vak_l=esp_l+esp_extra_l;
esp_vak_b=esp_b+esp_extra_b;
esp_z=bodem+esp_steun_h;
esp_x=wand+esp_vak_l;
usb_z=esp_z+usb_dz;
vb=boost_b+boost_extra_b;
vl=boost_l+boost_extra_l;
// De grootste middenprint bepaalt de vereiste lengte.
vak_l=max(vl+3.2,pcb_l);
// Houd de uitlijning van de PCB en de kabelklem bij het inkorten van het ESP-bed.
bx=ceil(max(34,esp_x+7.5)+vak_l/2);
bz=8.5;
px=bx;
pz=bodem+pcb_steun_h;
B=2*ceil(max(39,(pcb_b+vb+20)/2,(esp_vak_b+36)/2));
py=-B/2+7.323+pcb_b/2;
by=B/2-7.9-max(19.2,vb)/2;
rail_vrij=boost_b-2*boost_rand;
rail_b=max(2.2,boost_rand+boost_extra_b/2+0.6);
rail_l=vl-4;
rail_y=(rail_vrij+rail_b)/2;
assert(boost_rand>boost_extra_b/2,"Maak de rail onder de print breder of verklein de breedtespeling.");
echo("Vrije ruimte tussen rails L, B, diepte vanaf de print",rail_l,rail_vrij,bz-bodem);
kx=ceil(bx+vak_l/2+9+klem_breedte/2);
kz=max(12.5,kabel_d/2+8);
ks=max(10.5,kabel_d/2+6);
kb=2*ks+11;
kh=max(7,kabel_d/2+2.5);
L=kx+klem_breedte/2+7;
H=max(26,bz+boost_h+3.5,esp_z+14,pz+14);
D=4;
p=6.5;
kr=(kabel_d+groef_correctie)/2+0.2;
kd=0.2+indrukking/2;
door_d=kabel_d+doorvoer_speling+doorvoer_correctie;
boring=insert_d+insert_correctie;
assert(pcb_hart/2+abs(pcb_dx)+3<pcb_l/2,"Gaten te dicht bij de rand");
assert(abs(pcb_dy)+4.5<pcb_b/2);
assert(pz-insert_diepte>=1.8,"Maak de printsteunen hoger of kies een kortere insert.");
assert(boring<=4.6,"Controleer de maat van je insert en de printcorrectie.");
echo("Printsteunen h.o.h., PCB-midden",pcb_hart,px,py);
echo("Gat in wand, hoogte gesloten klem, insertboring",door_d,2*(kr-kd),boring);
echo("Vrije maat ESP",esp_vak_l,esp_vak_b);
assert(esp_steun_b<=esp_vak_b-3,"ESP-steun is te breed");
assert(esp_band_x+5.5<esp_vak_l,"Schuif de ESP-band naar de USB-poort");
assert(kz-kabel_d/2>bodem+1.5);
echo("Bak L, B, H (zonder oren of deksel)",L,B,H);
echo("Wandgaten h.o.h., totale breedte",B+16,B+32);
echo("Vrije maat step-up",vl,vb,"USB-hart t.o.v. buitenbodem",usb_z);
echo("Klemdikte en hartafstand",kh,2*ks);

// Afgeronde rechthoeken, steeds gecentreerd in XY. Z is de onderkant.
module rr2(l,b,r) {
  offset(r=r,$fn=72) square([l-2*r,b-2*r],center=true);
}
module rr(x,y,z,l,b,h,r) {
  translate([x,y,z]) linear_extrude(h) rr2(l,b,r);
}
module blok(x,y,z,l,b,h) {
  translate([x-l/2,y-b/2,z]) cube([l,b,h]);
}
module gat(x,y,z,d,h) { translate([x,y,z]) cylinder(d=d,h=h); }
module insert(x,y,z,d=boring) {
  gat(x,y,z-insert_diepte,d,insert_diepte+eps);
  translate([x,y,z-0.32]) cylinder(d1=d,d2=d+0.74,h=0.37);
}
module mantel(h,c1,c2) {
  hull(){
    rr(L/2,0,0,L-2*c1,B-2*c1,0.02,rad-c1);
    rr(L/2,0,c1,L,B,h-c1-c2,rad);
    rr(L/2,0,h-0.02,L-2*c2,B-2*c2,0.02,rad-c2);
  }
}
module oor(s) {
  translate([L/2,s*B/2,0]) scale([1,s,1])
  difference(){
    hull(){
      translate([0,8,0]) cylinder(r=8,h=4.5);
      for(a=[-1,1]) translate([a*11,-1,0]) cylinder(r=2.0,h=4.5);
    }
    gat(0,8,-eps,muurgat,5);
    translate([0,8,3.95]) cylinder(d1=muurgat,d2=muurgat+1.2,h=0.6);
  }
}
module usb() {
  translate([-eps,usb_dy,usb_z]) rotate([0,90,0]) {
    linear_extrude(wand+2*eps) rr2(usb_h,usb_b,1.5);
    if(stekker_diepte>0)
      linear_extrude(stekker_diepte+eps) rr2(stekker_h,stekker_b,2.4);
  }
}
module esp() {
  // Tunnel evenwijdig aan Y, 10 x 2 mm zoals in pedaal-3.
  difference(){
    blok((esp_x+wand-eps)/2,0,bodem-eps,esp_vak_l+eps,esp_steun_b,esp_steun_h+eps);
    blok(wand+esp_band_x,0,bodem-2*eps,10,esp_steun_b+1,2+2*eps);
  }
  for(s=[1,-1]){
    blok(wand+0.72,s*(esp_vak_b/2+0.75),bodem-eps,1.56,1.5,esp_steun_h+2+eps);
    blok(esp_x,s*(esp_vak_b/2+0.75),bodem-eps,3,1.5,esp_steun_h+2+eps);
    blok(esp_x+0.75,s*(esp_vak_b/2-0.74),bodem-eps,1.5,1.56,esp_steun_h+2+eps);
  }
}
module stepup(){
  // Doorlopende open ruimte, tot aan de binnenbodem. De pinnen kunnen aan beide kanten zitten.
  // De tunneltjes in beide rails liggen in elkaars verlengde.
  translate([bx,by,0]){
    for(s=[-1,1]){
      difference(){
        rr(0,s*rail_y,bodem-eps,rail_l,rail_b,bz-bodem+eps,0.5);
        for(i=[-1,0,1])
          blok(i*vl/4,s*rail_y,bodem-2*eps,5.6,rail_b+2,2.6+2*eps);
      }
      // Aanslagen voor de korte zijden en hoekgeleiders voor de lange zijden.
      blok(s*(vl/2+0.8),0,bodem-eps,1.6,5,bz-bodem+1.5+eps);
      for(t=[1,-1])
        blok(s*(vl/2-3),t*(vb/2+0.8),bodem-eps,4,1.6,bz-bodem+1.5+eps);
    }
  }
}
module meetprint(){
  // Steunen voor de twee centrale M3-gaten. Houd soldeer en sporen op deze plekken vrij.
  for(s=[-1,1]) {
    x=px+pcb_dx+s*pcb_hart/2; y=py+pcb_dy;
    difference(){
      union(){
        gat(x,y,bodem-eps,8.4,pcb_steun_h+eps);
        translate([x,y,bodem-eps]) cylinder(h=1.5+eps,d1=11.4,d2=8.4);
      }
      insert(x,y,pz);
    }
  }
}
module proef_pcb(){
  translate([-px-pcb_dx,-py-pcb_dy,0]){
    rr(px+pcb_dx,py+pcb_dy,0,pcb_hart+14,14,bodem,3);
    meetprint();
  }
}
// Van de afgeschuinde hoek naar rechts 4.0, 4.1, 4.2, 4.3 mm, onafhankelijk van de ingestelde compensatie.
module proef_inserts(){
  difference(){
    linear_extrude(insert_diepte+2) polygon([[0,0],[47,0],[47,13],[4,13],[0,9]]);
    for(i=[0:3]) insert(7+11*i,6.5,insert_diepte+2,4+0.1*i);
  }
}
// Doorgaande ronde boring met verzachte randen aan weerszijden.
module kanaal(x,z,len,r,f){
  translate([x,0,z]) rotate([0,90,0]){
    translate([0,0,-len/2-eps]) cylinder(h=len+2*eps,r=r);
    translate([0,0,-len/2-eps]) cylinder(h=f+eps,r1=r+f+eps,r2=r);
    translate([0,0,len/2-f]) cylinder(h=f+eps,r1=r,r2=r+f+eps);
  }
}
module onderklem(){
  difference(){
    rr(kx,0,bodem-eps,klem_breedte,kb,kz-bodem+eps,3);
    kanaal(kx,kz+kd,klem_breedte,kr,0.9);
    for(s=[1,-1]) insert(kx,s*ks,kz);
  }
}
// De vlakke buitenzijde ligt op het bed. De groef wijst naar boven.
module klem(){
  difference(){
    rr(0,0,0,klem_breedte,kb,kh,3);
    kanaal(0,kh+kd,klem_breedte,kr,0.9);
    for(s=[1,-1]) gat(0,s*ks,-eps,m3_door,kh+2*eps);
  }
}
module bak(){
  difference(){
    union(){
      difference(){
        mantel(H,0.55,0.4);
        rr(L/2,0,bodem,L-2*wand,B-2*wand,H,rad-wand);
      }
      for(s=[-1,1]) oor(s);
      for(x=[p,L-p],s=[1,-1]) {
        y=s*(B/2-p);
        gat(x,y,bodem-eps,10,H-bodem+eps);
      }
      esp(); stepup(); meetprint(); onderklem();
    }
    for(x=[p,L-p],y=[-B/2+p,B/2-p]) insert(x,y,H);
    usb();
    kanaal(L-wand/2,kz,wand,door_d/2,0.55);
  }
}
module spoor(a,b,r=0.66) {
  hull(){translate(a) circle(r=r,$fn=26);translate(b) circle(r=r,$fn=26);}
}
module symbool(){
  // Een ondiepe contour en twee golven, zonder aparte onderdelen.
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
    if(embleem) translate([L/2,0,-eps]) mirror([0,1,0]) linear_extrude(0.5+eps) symbool();
  }
}
module proef_usb(){
  difference(){
    union(){
      blok((esp_x+4)/2,0,0,esp_x+4,esp_vak_b+10,bodem);
      blok(wand/2,0,0,wand,esp_vak_b+10,usb_z+stekker_h/2+2);
      esp();
    }
    usb();
  }
}
module proef_boost(){
  translate([-bx,-by,0]){
    rr(bx,by,0,vl+6,vb+6,bodem,1.5);
    stepup();
  }
}
module proef_kabel(){
  start=kx-klem_breedte/2-2;
  translate([-start,0,0]) difference(){
    union(){
      blok((start+L)/2,0,0,L-start,kb+4,bodem);
      blok(L-wand/2,0,0,wand,kb+4,kz+door_d/2+2);
      onderklem();
    }
    kanaal(L-wand/2,kz,wand,door_d/2,0.55);
  }
  translate([L-start+klem_breedte/2+5,0,0]) klem();
}
module montage(){
  color("#dbe3e4") bak();
  color("#196776") translate([kx,0,kz+kh]) rotate([180,0,0]) klem();
  %color("DimGray") translate([kx-klem_breedte/2-5,0,kz]) rotate([0,90,0]) cylinder(d=kabel_d,h=50);
  %color("Black") blok((wand+esp_x)/2,0,esp_z,esp_l,esp_b,1.6);
  %color("CornflowerBlue") blok(bx,by,bz,boost_l,boost_b,boost_h);
  %color("SeaGreen") blok(px,py,pz,pcb_l,pcb_b,1.6);
  color("#a4b9bd") translate([0,0,H+29+D]) rotate([180,0,0]) deksel();
}
if(onderdeel=="bak") bak();
if(onderdeel=="deksel") deksel();
if(onderdeel=="klem") klem();
if(onderdeel=="proef_usb") proef_usb();
if(onderdeel=="proef_boost") proef_boost();
if(onderdeel=="proef_pcb") proef_pcb();
if(onderdeel=="proef_inserts") proef_inserts();
if(onderdeel=="proef_kabel") proef_kabel();
if(onderdeel=="montage") montage();
if(onderdeel=="printset"){
  translate([0,B/2+16,0]) bak();
  translate([0,B+39+B/2,0]) deksel();
  translate([L+klem_breedte/2+7,B/2+16,0]) klem();
}
