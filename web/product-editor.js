// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './execution-editor.js';
import {mountWorkbench} from './instrument-workbench.js';
export async function mountHtmlEditor(plugin,root,options={}){
 return mountInstrument(plugin,root,options,{
  product:'Dueto',noun:'part',plural:'parts',actions:{count:null},
  tabs:['All','Play','Body','Beater','Execution','Mix','Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Steps','Library','MIDI'],
  workPages:['Steps','Library','MIDI'],
  surfaces:layout=>(layout?.slot===2?['Front','Bend','Side']:['Head','Rim','Shell']).map((label,id)=>({id:id+1,label,round:layout?.slot!==2&&id===0})),
  defaultNote:layout=>36+12*(layout?.slot||0),
  mountExecution:mountExecutionEditor,
  mountWorkbench:(host,opts)=>mountWorkbench(host,opts,{product:'dueto',storageDir:'.dueto',stepsPerSlot:32,stepsPerBar:16,factoryKits:[{id:8,label:'Sol de Cuba'},{id:9,label:'Studio II'}],libraryActions:[{id:6,label:'Toggle left-handed'},{id:7,label:'Toggle GM channel 10'}],midiActions:[{id:10,action:61,label:'Record surface MIDI',active:'surfaceRecording',activeLabel:'Finish surface MIDI',download:{property:'pulsoSurfaceDownload',filename:'dueto-surface.mid',type:'audio/midi'}}]})
 });
}

export default mountHtmlEditor;
