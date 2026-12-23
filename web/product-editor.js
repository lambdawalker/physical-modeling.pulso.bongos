// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './product-execution.js';
import {mountWorkbench} from './instrument-workbench.js';
export async function mountHtmlEditor(plugin,root,options={}){
 return mountInstrument(plugin,root,options,{
  styles:['product-editor.css'],
  product:'Dueto',noun:'part',plural:'parts',actions:{count:null},
  tabs:['All','Play','Body','Execution','Mix','Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Steps','Library','MIDI'],
  workPages:['Steps','Library','MIDI'],
  surfaces:layout=>layout?.aim?.surfaces||[],
  defaultNote:layout=>36+12*(layout?.slot||0),
  mountExecution(root,view,release){
   const editor=mountExecutionEditor(root,view,release);
   function diceButton(label,action,faces){
    const button=document.createElement('button');
    button.type='button';
    button.title=label;
    button.setAttribute('aria-label',label);
    button.className='drum-dice-button';
    button.textContent=faces;
    button.onclick=()=>{
     view.editor._pulso_ui_action(action,0,0);
     view.editor._pulso_ui_layout(0);
    };
    return button;
   }
   const randomize=diceButton('Randomize drum',72,'⚂');
   const randomizeAll=diceButton('Randomize all drums (±20%)',73,'⚃⚂');
   const diceButtons=document.createElement('div');
   diceButtons.className='drum-dice-buttons';
   diceButtons.append(randomize,randomizeAll);
   root.querySelector('.instrument-header').append(diceButtons);
   return {...editor,dispose(){diceButtons.remove();editor.dispose();}};
  },
  mountWorkbench:(host,opts)=>mountWorkbench(host,opts,{product:'dueto',storageDir:'.dueto',stepsPerSlot:32,stepsPerBar:16,factoryKits:[{id:8,label:'Sol de Cuba 1'},{id:11,label:'Sol de Cuba 2'},{id:9,label:'Studio II'}],libraryActions:[{id:6,label:'Toggle left-handed'},{id:7,label:'Toggle GM channel 10'}],midiActions:[{id:10,action:61,label:'Record surface MIDI',active:'surfaceRecording',activeLabel:'Finish surface MIDI',download:{property:'pulsoSurfaceDownload',filename:'dueto-surface.mid',type:'audio/midi'}}]})
 });
}

export default mountHtmlEditor;
