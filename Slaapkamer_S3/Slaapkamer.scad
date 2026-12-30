// WaterDetector | Slaapkamerstation, USB-C naar achteren
// Alle losse delen staan in printrichting. Kleurenvoorbeeld met F5.
onderdeel = "voorbeeld"; // [voorbeeld,bak,blauw,wit,beugel,pasproef,usbproef]
/* [Witte onderbak] */
H = 35;            // hoogte zonder het deksel van 4 mm
// Hartlijnen vanaf de linker buitenwand, gezien met USB aan de achterzijde
esp_x = 60.5;
amp_x = 60.5;
amp_y = 19;        // vanaf de voorrand
/* [Printplaatjes] */
// Werkelijke afmetingen, exclusief speling. De USB-poort wijst naar achter.
esp_print_b = 18.2;
esp_print_l = 25.5;
amp_print_b = 18;
amp_print_l = 19;
speling = 0.30;   // per kant, behalve de eerder passende S3-breedte
esp_speling_b = 0.35;
usb_hoogte = 11.6; // hart boven tafel
usb_offset = 0;
/* [Kabelbinders] */
tunnel_b = 6.4;
tunnel_h = 3.2;
/* [Voorpaneel] */
knop_d = 12.4;
led_d = 6.4;
speaker_l = 31;
speaker_b = 28;
speaker_h = 15;
schuim = 0.8;
wit_dikte = 0.8;
insert_d = 4;
insert_diept = 7;
/* [Hidden] */
L=112; B=76; D=4; vloer=2.6; muur=2.6; eps=0.05; rad=8;
esp_b=esp_print_b+2*esp_speling_b;
esp_l=esp_print_l+2*speling;
amp_b=amp_print_b+2*speling;
amp_l=amp_print_l+2*speling;
bed_h=5.5;
esp_y=B-muur-esp_l/2;
sx=34; sy=38; knop_x=82; knop_y=18;
sp_y=speaker_b/2+7;
sp_h=speaker_h+schuim;
$fn=64;
assert(sp_h<18.1 && speaker_l<38 && speaker_b<32);
assert(esp_l<34 && esp_b<=23 && amp_l<=28 && amp_b<=25);
assert(H>=33);
assert(tunnel_b>=3 && tunnel_b+2.6<min(esp_l,amp_l)-8);
assert(tunnel_h>=2 && tunnel_h<=bed_h-2.2);
assert(amp_y-amp_l/2-1.5>muur && amp_y+amp_l/2+3<esp_y-esp_l/2);
assert(min(esp_x-esp_b/2,amp_x-amp_b/2) > sx+5.5); // beugel blijft vrij
assert(wit_dikte>0 && wit_dikte<D);
module r2(l,b,r) { offset(r=r) square([l-2*r,b-2*r],center=true); }
module rr(x,y,z,l,b,h,r=1) {
 translate([x,y,z]) linear_extrude(h) r2(l,b,r);
}
module gat(x,y,z,d,h){translate([x,y,z])cylinder(d=d,h=h);}
module omtrek(h,c1,c2){
 hull(){
  rr(L/2,B/2,0,L-2*c1,B-2*c1,0.02,rad-c1);
  rr(L/2,B/2,c1,L,B,h-c1-c2,rad);
  rr(L/2,B/2,h-0.02,L-2*c2,B-2*c2,0.02,rad-c2);
 }
}
module boring(x,y,top){
 gat(x,y,top-insert_diept,insert_d,insert_diept+eps);
 translate([x,y,top-0.34]) cylinder(d1=insert_d,d2=insert_d+0.74,h=0.39);
}
module hoeken(){for(x=[7,L-7],y=[7,B-7]) translate([x,y,0])children();}
module blok(x,y,z,l,b,h){
 translate([x-l/2,y-b/2,z])cube([l,b,h]);
}
// De sleuf begint vlak op de vloer. Beide monden lopen naar buiten toe
// 1 mm per kant uit, met een hogere inloop voor de punt van de kabelbinder.
module doorvoer(x,y,b) {
 w=(b-4)/2;
 blok(x,y,vloer-eps,b+6,tunnel_b,tunnel_h+eps);
 for(s=[1,-1]) hull(){
  blok(x+s*(w-1.5),y,vloer-eps,0.1,tunnel_b,tunnel_h+eps);
  blok(x+s*(w+0.1),y,vloer-eps,0.1,tunnel_b+2.2,tunnel_h+0.55+eps);
 }
}
module bed(x,y,b,l,usb=false){
 z=vloer+bed_h;
 difference(){
  union(){
   rr(x,y,vloer-eps,b-4,l,bed_h+eps,1.3);
   for(s=[1,-1],t=[1,-1]){
    blok(x+s*(b/2-0.5),y+t*(l/2-2.25),vloer-eps,4.2,4.5,bed_h+eps);
    blok(x+s*(b/2+0.8),y+t*(l/2-2.25),vloer-eps,1.6,4.5,bed_h+1.35+eps);
    if(!usb || t<0)blok(x+s*(b/2-1.8),y+t*(l/2+0.75),vloer-eps,5.6,1.5,bed_h+1.35+eps);
   }
  }
  doorvoer(x,y,b);
  // Vrije ruimte onder de PCB. Boven het bandje blijft 1,1 mm brugdikte.
  difference(){
   rr(x,y,z-1.6,b-9,l-2.6,1.8,1);
   blok(x,y,vloer,b,tunnel_b+1.2,tunnel_h+1.1);
  }
 }
}
module usb(){
 translate([esp_x+usb_offset,B+eps,usb_hoogte])rotate([90,0,0]){
  linear_extrude(muur+2*eps)r2(10.3,4.5,1.55);
  linear_extrude(1.7)r2(15.2,8.5,2);
 }
}
module bak(){
 difference(){
  union(){
   difference(){
    omtrek(H,1.1,0);
    rr(L/2,B/2,vloer,L-2*muur,B-2*muur,H,rad-muur);
   }
   hoeken()gat(0,0,vloer-eps,10.6,H-vloer+eps);
   bed(esp_x,esp_y,esp_b,esp_l,true);
   bed(amp_x,amp_y,amp_b,amp_l);
  }
  hoeken()boring(0,0,H);
  usb();
 }
}
module spoor(a,b,r=0.66){hull(){translate(a)circle(r=r,$fn=26);translate(b)circle(r=r,$fn=26);}}
module symbool(){
 difference(){
  hull(){translate([0,3.7])circle(4.5);translate([0,10.5])circle(0.7);}
  hull(){translate([0,3.7])circle(3.1);translate([0,8.2])circle(0.15);}
 }
 for(h=[-4,-8])for(i=[-10:9])spoor([i,h+0.8*sin(36*i)],[i+1,h+0.8*sin(36*(i+1))]);
}
module beeld(z,h){
 translate([82,B-59,z])mirror([0,1,0])linear_extrude(h)scale([0.75,0.75])symbool();
}
module openingen(){
 gat(knop_x,B-knop_y,-eps,knop_d,D+2*eps);
 for(x=[71,93])gat(x,B-39,-eps,led_d,D+2*eps);
 // Buitenrand blijft 4 mm dik, lokaal 2,5 mm om de moeren op te spannen.
 for(x=[71,93])gat(x,B-39,2.5,13,2);
 gat(knop_x,B-knop_y,2.5,21,2);
 for(i=[-4:4])let(l=2*sqrt(13*13-i*i*3.1*3.1))
  rr(sx+i*3.1,B-sy,-eps,1.72,l,D+2*eps,0.85);
}
module speakerhouder(){
 // Twee schroefbussen met ruimte voor montageoren tot 49 mm totaal.
 for(s=[1,-1]){
  gat(sx,B-sy+s*sp_y,D-eps,9.4,sp_h+eps);
  for(t=[1,-1]){
   rr(sx+s*(speaker_l/2+1.35),B-sy+t*(speaker_b/2-3),D-eps,1.8,5.6,6+eps,0.6);
   rr(sx+s*(speaker_l/2-3),B-sy+t*(speaker_b/2+1.35),D-eps,8,1.8,6+eps,0.6);
  }
 }
}
module blauw(){
 difference(){
  union(){
   omtrek(D,0.9,0.42);
   speakerhouder();
   for(s=[1,-1]){
    rr(L/2+s*(L/2-muur-1.2),B/2,D-eps,1.6,40,1.8+eps,0.6);
    rr(L/2,B/2+s*(B/2-muur-1.2),D-eps,27,1.6,1.8+eps,0.6);
   }
  }
  hoeken(){gat(0,0,-eps,3.6,D+2*eps);gat(0,0,-eps,6.8,1.85+eps);}
  for(s=[1,-1])boring(sx,B-sy+s*sp_y,D+sp_h);
  openingen();beeld(-eps,wit_dikte+eps);
 }
}
module beugel(){
 difference(){
  rr(0,0,0,10,2*sp_y+10,3.2,4.8);
  for(s=[1,-1])gat(0,s*sp_y,-eps,3.6,4);
 }
}
module pasproef(){
 difference(){
  union(){
   rr(36,38,0,57,58,D,4);
   rr(82,47,0,41,46,D,4);
   speakerhouder();
  }
  openingen();
  for(s=[1,-1])boring(sx,B-sy+s*sp_y,D+sp_h);
 }
}
// Eén kleine proefstrook met beide houders, de sleuven en de echte USB-wand.
module usbproef(){
 x0=min(esp_x-esp_b/2,amp_x-amp_b/2)-5.5;
 x1=max(esp_x+esp_b/2,amp_x+amp_b/2)+5.5;
 y0=amp_y-amp_l/2-4;
 translate([-x0,-y0,0])intersection(){
  bak();
  translate([x0,y0,-1])cube([x1-x0,B-y0+1,19]);
 }
}
if(onderdeel=="bak")bak();
else if(onderdeel=="blauw")blauw();
else if(onderdeel=="wit")beeld(0,wit_dikte);
else if(onderdeel=="beugel")beugel();
else if(onderdeel=="pasproef")pasproef();
else if(onderdeel=="usbproef")usbproef();
else{
 color("#E4E8EB")bak();
 translate([0,B,H+D])rotate([180,0,0]){
  color("#1457C9")blauw();
  color("white")beeld(0,wit_dikte);
  color("#B0B5BC")translate([sx,B-sy,D+sp_h])beugel();
 }
}
