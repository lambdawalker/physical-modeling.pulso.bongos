// SPDX-License-Identifier: MIT
// Native-owned presentation data and actions for the HTML interface.
int browserCatalogSlot=-1,browserVisiblePanel=0;
void browserWrite(int id,float value){
 if(id<0||id>=duetoexec::end||!std::isfinite(value))return;
 if(id>=total&&id<duetoexec::first){editParameter(id,true);parameterChanged(id,value);setParameterValue(id,value);editParameter(id,false);}
 else write(id,value);
}
void browserPanels(bool catalog){
 namespace fx=pm::dsp::studio;auto& p=wk.studioPanel;auto mic=wk.micStrip();
 bool rebuild=catalog||browserCatalogSlot!=wk.current;browserCatalogSlot=wk.current;
 pm::ui::browser::studio(p,rebuild);pm::ui::browser::recording(p,mic,rebuild,browserVisiblePanel==1);
 if(rebuild){
  EM_ASM({Module.duetoCatalog=({groups:{},owners:{},categories:{},choices:{},profiles:[],work:{arrange:[],strokes:[]}});});
  for(int b=0;b<maxSlots;b++)for(int f=0;f<stride;f++){
   int id=baseFor(b)+f;if(canonical::retired(id)||meter(id))continue;
   EM_ASM({Module.duetoCatalog.owners[$0]=({slot:$1,mic:$2?"A":""});},id,b,f==Mic||f==Distance||f==Axis);
   auto s=spec(id);if(s.choices){EM_ASM({Module.duetoCatalog.choices[$0]=[];},id);for(int v=int(s.low);v<=int(s.high);v++)EM_ASM({Module.duetoCatalog.choices[$0].push(UTF8ToString($1));},id,s.choices[v]);}
  }
  static constexpr const char* groups[]={"Play","Body","Beater","Release","Mix","Environment","Player","Groove"};
  int saved=wk.page;for(int page=0;page<8;page++){
   wk.page=page;for(int id:wk.shown())EM_ASM({(Module.duetoCatalog.groups[UTF8ToString($0)]||=[]).push(String($1));},groups[page],id);
   int selected=wk.current;for(int b=0;b<maxSlots;b++){wk.current=b;for(int id:wk.shown())EM_ASM({(Module.duetoCatalog.categories[$0]||=[]).push(UTF8ToString($1));},id,groups[page]);}wk.current=selected;
  }wk.page=saved;
  EM_ASM({(Module.duetoCatalog.groups.Body||=[]).push(String($0));(Module.duetoCatalog.categories[$0]||=[]).push("Body");},Linked);
  for(int id=duetoexec::beaterFirst;id<duetoexec::end;id++)EM_ASM({Module.duetoCatalog.owners[$0]=({slot:2,label:'Campana'});Module.duetoCatalog.categories[$0]=(['Beater','Material']);},id);
  for(int f=pm::model::hands;f<=pm::model::rightTouch;f++)EM_ASM({(Module.duetoCatalog.groups.Player||=[]).push(String($0));(Module.duetoCatalog.categories[$0]||=[]).push('Player','Hands','Humanize');},p.options.base+f);
  for(int b=0;b<maxSlots;b++)for(int f=0;f<fx::localCount;f++){auto m=mic;m.slot=b;EM_ASM({Module.duetoCatalog.owners[$0]=({slot:$1,mic:UTF8ToString($2)});Module.duetoCatalog.categories[$0]=Array.of('Mics','Microphones','Recording');},p.local(m,f),b,f<=fx::backA||f==fx::levelA||f==fx::muteA?"A":f==fx::alignTime?"A/B":"B");}
  for(int f=0;f<fx::microphone;f++)EM_ASM({Module.duetoCatalog.categories[$0]=Array.of('FX','Strip','Recording');},p.base+f);
  for(int f=0;f<fx::globalCount;f++)EM_ASM({Module.duetoCatalog.categories[$0]=[$1?'Room Space FX Recording':'Shape FX Recording'];},p.global(f),f>=fx::syncNote&&f<=fx::impulse);
  for(int f=0;f<pm::model::fields;f++)if(p.options.exposes(f))EM_ASM({(Module.duetoCatalog.categories[$0]||=[]).push('Model','Studio','I/O');},p.options.base+f);
  for(int i=0;i<profileCount(wk.current);i++){int n=order[profileBase(wk.current)+i];EM_ASM({Module.duetoCatalog.profiles.push({id:$0,name:UTF8ToString($1)});},n,drums[n].name);}
  for(int id:{int(ClockMode),int(Bpm),int(Preset),int(custom),int(Swing)}){
   auto s=spec(id);EM_ASM({Module.duetoCatalog.work.arrange.push(String($0));},id);
   if(s.choices){EM_ASM({Module.duetoCatalog.choices[$0]=[];},id);for(int v=int(s.low);v<=int(s.high);v++)EM_ASM({Module.duetoCatalog.choices[$0].push(UTF8ToString($1));},id,s.choices[v]);}
  }
  for(int i=0;i<strokes;i++)EM_ASM({Module.duetoCatalog.work.strokes.push(UTF8ToString($0));},i==Flam?"Rebound":strokeName(wk.current,i));
  EM_ASM({Object.assign(Module.duetoCatalog.work,{transport:String($0),tempo:String($1),pattern:String($2),edited:String($3),seed:String($4),factoryCC:String($5),peak:$6,stepMeter:$7});},ClockMode,Bpm,Preset,custom,Seed,FactoryCC,Peak,stepMeter);
 }
 EM_ASM({Object.assign(Module.duetoLayout,{slot:$0,count:$1,max:$2,profile:$3,catalog:Module.duetoCatalog,studio:Module.pulsoStudio,recording:Module.pulsoRecording,work:{...Module.duetoCatalog.work,slot:$4,step:$5,bar:$6,learn:$7,message:UTF8ToString($8),cells:[]}});},wk.current,slots(wk.a),maxSlots,int(wk.values()[Profile]),wk.slot,wk.step,wk.bar,wk.learn,wk.message);
 EM_ASM({Module.duetoLayout.partNames=(['Macho','Hembra','Campana']);Module.duetoLayout.profileNote=36+12*$0;Module.duetoLayout.work.partNames=Module.duetoLayout.partNames;Module.duetoLayout.work.product='dueto';Module.duetoLayout.work.surfaceRecording=!!$1;},wk.current,wk.take.bpm!=0);
 for(int part=0;part<slots(wk.a);part++){
  int id=int(wk.a[baseFor(part)+Profile]);
  EM_ASM({Module.duetoLayout.slots.push({name:UTF8ToString($0),code:UTF8ToString($1)});},drums[id].name,ui::profileCode(id));
 }
 EM_ASM({Module.duetoLayout.camera=({yaw:$0,pitch:$1,zoom:$2,x:$3,y:$4,focus:!!$5});Module.duetoLayout.aim=({x:$6,y:$7,face:$8,velocity:$9});},pose.yaw,pose.pitch,pose.zoom,pose.pan.x,pose.pan.y,pose.focus,wk.surfaces[wk.current].aim.point.x,wk.surfaces[wk.current].aim.point.y,wk.surfaces[wk.current].aim.point.face,wk.surfaces[wk.current].velocity);
 EM_ASM({Object.assign(Module.duetoLayout.camera,{vibration:!!$0,hands:!!$1});},pose.vibrate,pose.hands);
 auto& variation=wk.auditionVariation[wk.current];
 EM_ASM({Object.assign(Module.duetoLayout.aim,{spreadX:$0,spreadY:$1,rotation:$2,variationShape:$3});},variation[0],variation[1],variation[2],variation[3]);
 EM_ASM({Module.duetoLayout.aim.surfaces=[];});
 for(int face=0;face<3;face++){
  pm::ui::browser::surface(wk.book().surface(wk.current,face));
  EM_ASM({Module.duetoLayout.aim.surfaces.push(Object.assign({id:$0,label:UTF8ToString($1)},Module.pulsoSurface));},face+1,pm::ui::HandSurface::areaName(face,wk.current==Campana));
 }
 if(browserVisiblePanel==2)for(int b=0;b<slots(wk.a);b++)for(int j=0;j<32;j++){auto s=score(wk.a,-1,b,j);EM_ASM({Module.duetoLayout.work.cells.push({art:$0,velocity:$1,ms:$2});},s.art,s.velocity,s.ms);}
}
bool browserPanelAction(int action,float value,float other){
 auto write=[&](int id,float v){browserWrite(id,v);};
 if(pm::ui::browser::recordingAction(wk.studioPanel,wk.micStrip(),action,value,write))return true;
 switch(action){
 case 0:if(value>=0&&value<maxSlots)wk.select(int(value));break;
 case 1:break;
 case 2:if(value>=profileBase(wk.current)&&value<profileBase(wk.current)+profileCount(wk.current))wk.loadProfile(int(value),write);break;
 case 3:wk.loadProfile(stepProfile(int(wk.values()[Profile]),value<0?-1:1),write);break;
 case 4:wk.auditionEdit(pm::ui::SurfacePad::Position,value,other);break;
 case 5:wk.surfaces[wk.current].velocity=std::clamp(int(value),1,127);break;
 case 6:wk.auditionEdit(pm::ui::SurfacePad::Face,value-1,0);break;
 case 7:wk.auditionEdit(pm::ui::SurfacePad::Audition,0,0);flushContact();break;
 case 8:pose.toggleFocus();break;
 case 9:pose.resetView();break;
 case 10:pose.vibrate=!pose.vibrate;break;
 case 11:pose.hands=!pose.hands;break;
 case 12:pose.yaw=value;pose.pitch=std::clamp(other,-1.5f,1.5f);break;
 case 13:pose.zoom=std::clamp(value,.45f,2.1f);pose.focus=other!=0;break;
 case 14:pose.pan.x=value;pose.pan.y=other;break;
 case 15:wk.auditionEdit(pm::ui::SurfacePad::Variation,value,other);break;
 case 16:wk.auditionEdit(pm::ui::SurfacePad::Rotation,value,0);break;
 case 17:wk.auditionEdit(pm::ui::SurfacePad::Shape,value,0);break;
 case 50:{int index=int(value);if(index<0||index>=slots(wk.a)*32)break;wk.select(index/32);wk.step=index%32;wk.bar=wk.step/16;auto h=wk.selectedStep();if(other)h={};else if(!h.velocity)h={Open,100};wk.edit(h,write);break;}
 case 51:case 52:case 53:{auto h=wk.selectedStep();if(action==51)h.art=std::clamp(int(value),0,int(strokes)-1);else if(action==52)h.velocity=std::clamp(int(value),1,127);else h.ms=std::clamp(int(value),-24,24);if(action==51&&!h.velocity)h.velocity=100;wk.edit(h,write);break;}
 case 54:for(int i=Gestures::end;i<Gestures::total;i++)write(i,0);for(int b=0;b<maxSlots;b++)for(int s=0;s<32;s++)write(grid(b,s),factoryStep(int(wk.a[Preset]),b,s,slots(wk.a)).pack());write(custom,1);break;
 case 56:wk.bar=std::clamp(int(value),0,1);wk.step=wk.step%16+16*wk.bar;break;
 case 60:wk.slot=std::clamp(int(value),1,8);break;
 case 61:if(value>=1&&value<=10){if(int(value)==10){EM_ASM({Module.pulsoSurfaceDownload=null;});bool saved=wk.recordSurface();if(saved)EM_ASM({try{Module.pulsoSurfaceDownload=FS.readFile(UTF8ToString($0));}catch{}},wk.file);}else wk.kit(int(value),write);}break;
 case 62:{wk.saveMidi();EM_ASM({try{Module.pulsoDownload=FS.readFile(UTF8ToString($0));}catch{Module.pulsoDownload=null;}},wk.file);break;}
 case 70:if(value==0)wk.kit(4,write);else if(value==1)wk.kit(5,write);break;
 case 71:if(wk.learn==-2&&value>=0&&value<Executions::first&&!meter(int(value))&&!canonical::retired(int(value))){wk.learn=int(value);wk.message="Move a MIDI controller";}break;
 case 90:browserVisiblePanel=std::clamp(int(value),0,2);break;
 default:return false;
 }return true;
}
