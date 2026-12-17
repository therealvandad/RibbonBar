// Studio's offline editor. Imported layouts can reference only shipped controls.
let tutorial=0, compareA,compareB,calibration=1
const sections=['Start','Layout','Touch','Access','Devices','Time','Color','Privacy','Share','Recovery']
const flagGroups={
 Touch:[['fine','Fine adjustment along edges'],['cancel','Slide off to cancel'],['step','Tap for one percent steps'],['doubleReset','Double tap to reset'],['lock','Second finger locks the value'],['coast','Flick momentum'],['trail','Show adjustment trail'],['cues','Different sounds for light and audio']],
 Access:[['speak','Speak before activating'],['second','Require a second tap'],['mono','Monochrome editor preview']],
 Devices:[['perDevice','Recall volumes saved in Devices'],['accessory','Alert for supported HID batteries']],
 Time:[['silent','Silent timers'],['callSilent','Silence when the input device is active or a call app is in front']],
 Privacy:[['hideTitles','Always mask task and folder names'],['holdLaunch','Hold before opening URLs or running shortcuts']],
 Recovery:[['reclaim','Restore RibbonBar if the bar disappears'],['lowPower','Pause motion in Low Power Mode']]
}
const limits={
 Layout:[['grid','Finger grid, points',0,30,1],['gapAt','Blank zone position %',0,100,1],['dead','Blank zone width',0,240,5]],
 Touch:[['volume','Reset volume %',0,100,1],['brightness','Reset brightness %',4,100,1]],
 Access:[['repeat','Ignore repeats for seconds',0,2,.1],['hold','Default hold seconds',.3,3,.1]],
 Devices:[['quiet','Quiet level %',0,70,1],['quietMin','Quiet minutes',1,90,1],['homeLight','Home %',4,100,1],['travelLight','Travel %',4,100,1],['readingLight','Reading %',4,100,1],['readingMin','Reading minutes',1,120,1],['warning','Accessory warning %',5,50,5]],
 Privacy:[['clipMinutes','Forget manual clip after minutes (0 keeps it)',0,90,1]],Recovery:[['fps','Animation budget, frames per second',2,24,1]]
}
function showControlInfo(a){
 return ({app:'Opens the chosen app',key:'Sends a keyboard shortcut to the active app',text:'Copies a snippet, replacing clipboard text',folder:'Opens a folder',level:'Changes the device level',media:'Sends a system media key',page:'Opens '+a.value,art:'Tap for '+a.value,url:'Opens an external address',shortcut:'Runs an existing Apple Shortcut'})[a.kind]||a.label
}
function pageFit(){
 let list=c.pages[p],limit=p==='Home'?16:c.limit
 let left=list.slice(limit).map(x=>c.actions[x].label)
 return left.length?'Continues on later rows • '+left.join(' · '):'Fits on one row'
}
function shareData(ids){
 let keys=ids.filter(k=>Object.hasOwn(d.actions,k)&&!['app','folder','text','url','shortcut','key','recent'].includes(d.actions[k].kind))
 return {format:'RibbonBar/2',buttons:keys.map(id=>({id,width:c.actions[id].w,color:c.actions[id].hex||null})),gap:c.gap,radius:c.radius}
}
function checkShare(txt){
 let obj=JSON.parse(txt)
 if(obj.format!=='RibbonBar/2'||!Array.isArray(obj.buttons)||!obj.buttons.length||obj.buttons.length>64)throw Error('Use a RibbonBar/2 layout with 1–64 keys.')
 if(obj.buttons.some(a=>typeof a.id!=='string'))throw Error('Missing button ID.');let safe=new Set(shareData(Object.keys(d.actions).filter(k=>c.actions[k])).buttons.map(a=>a.id))
 for(let a of obj.buttons)if(!safe.has(a.id)||typeof a.width!=='number'||a.width<.4||a.width>10||(a.color!==null&&(typeof a.color!=='string'||!/^[a-f0-9]{6}$/i.test(a.color))))throw Error('Unsupported or invalid control.')
 return obj.buttons.map(({id,width,color})=>({id,width,color}))
}
function openTools(section='Start'){
 $('looks').hidden=true;$('tools').hidden=false
 let box=$('work'),nav=$('toolsNav'),prefs=c.prefs
 box.replaceChildren();nav.replaceChildren();$('tools').scrollTop=0
 function el(type,text,root=box){let n=document.createElement(type);n.textContent=text;root.append(n);return n}
 function btn(title,fn,root=box){let n=el('button',title,root);n.onclick=fn;return n}
 for(let name of sections)btn(name,()=>openTools(name),nav).className=section===name?'sel':''
 function title(t){el('h2',t)}function note(t){return el('p',t)}
 function change(fn){before();fn();draw();items()}
 function input(l,k,type='text',data=prefs,opt=[]){
 let r=el('label',l),e=el(type==='select'?'select':'input','',r)
 if(type==='select')for(let x of opt)e.add(new Option(x,x))
 else e.type=type
 if(type==='checkbox')e.checked=data[k]
 else e.value=data[k]??''
 e.onchange=()=>change(()=>data[k]=type==='checkbox'?e.checked:e.value)
 return e}
 function choice(l,names){let v={x:names[0]};return input(l,'x','select',v,names)}
 title(section+'  /  '+p)
 for(let [k,l] of flagGroups[section]||[])input(l,k,'checkbox')
 for(let [k,l,min,max,step] of limits[section]||[]){
 let r=el('label',l),o=el('output',prefs[k],r),e=el('input','',r)
 e.type='range';e.min=min;e.max=max;e.step=step;e.value=prefs[k]
 e.oninput=()=>o.textContent=e.value;e.onchange=()=>change(()=>prefs[k]=+e.value)
 }
 if(section==='Start'){
 note('Pick your preferred reach and daily task. These controls are added to Home only when you choose a layout.')
 let hand=choice('Preferred side',['Right','Left']),reach=choice('Target size',['Standard','Large']),task=choice('Most used',['Sound','Reading','Timers'])
 let message=note('')
 const recommend=()=>{let ids=task.value==='Sound'?['m1','volume','clock']:task.value==='Reading'?['brightness','lightRead','clock']:['timer','moreTime','pause']
 if(reach.value==='Large')ids.splice(1,0,'m5')
 if(hand.value==='Left')ids.reverse()
 message.textContent=ids.map(x=>c.actions[x].label).join('  ·  ');return ids}
 for(let q of [hand,reach,task])q.onchange=recommend;recommend()
 btn('Use recommendation',()=>{change(()=>{p='Home';index=0;c.pages.Home=recommend();c.reverse=false});openTools('Layout')})
 btn('Test 7 touch zones',()=>bridge.postMessage('test'))
 title('Writing and files')
 note('Use Selection for quotes, word counts, dates and input languages. File tools → Select chooses files. Size totals bytes, Move and Rename preview changes, and Shelf lets you drag them between windows. Add folders with Favorite.')
 title('Practice a gesture')
 let lessons=['Drag the dot to adjust a value','Double-click the rail to reset','Hold the dot for a moment to reveal a larger target']
 note(lessons[tutorial]);let track=el('div','');track.className='lesson';let dot=el('b','',track)
 function replay(){dot.getAnimations().forEach(x=>x.cancel());dot.animate(tutorial===0?[{left:'10%'},{left:'83%'}]:tutorial===1?[{left:'75%'},{left:'75%'},{left:'50%'}]:[{transform:'scale(1)'},{transform:'scale(1.7)'}],{duration:1200,fill:'forwards'})}
 track.onpointerdown=e=>{dot.getAnimations().forEach(x=>x.cancel());track.setPointerCapture(e.pointerId);if(tutorial===2)replay()}
 track.onpointermove=e=>{if(e.buttons&&tutorial===0)dot.style.left=Math.min(96,Math.max(1,(e.clientX-track.getBoundingClientRect().left)*100/track.clientWidth))+'%'}
 track.ondblclick=()=>{dot.style.left='50%'};replay()
 btn('Replay',replay);btn('Next lesson',()=>{tutorial=(tutorial+1)%3;openTools('Start')})
 title('Shortcut sandbox')
 let key=el('input','');key.placeholder='Try a keyboard shortcut'
 key.onkeydown=e=>{if(e.key==='Tab')return;e.preventDefault();key.value=[e.metaKey?'⌘':'',e.ctrlKey?'⌃':'',e.altKey?'⌥':'',e.shiftKey?'⇧':'',e.key].join(' ')}
 note('This practice field sends no commands. macOS may still handle reserved system shortcuts.')
 btn('Permissions and data use',()=>openTools('Privacy'))
 }
 if(section==='Layout'){
 note(pageFit());note('Pins stay near the beginning. Move seldom-used controls into Drawer, reachable from the grid.')
 for(let side of ['Left','Right']){
 btn('Save '+side,()=>change(()=>{c.hands??={};c.hands[side]=[...c.pages[p]]}))
 btn('Load '+side,()=>{if(c.hands?.[side])change(()=>{c.pages[p]=[...c.hands[side]];index=0})})}
 btn('Restore this page',()=>{if(d.pages[p]){change(()=>{c.pages[p]=[...d.pages[p]];index=0});openTools(section)}})
 btn('Move selected to drawer',()=>{if(p!=='Drawer'&&c.pages[p].length){change(()=>c.pages.Drawer.push(...c.pages[p].splice(index,1)));openTools(section)}})
 title('Compare two designs')
 let names=c.looks.map(x=>x.name),first=choice('A',names),second=choice('B',names),pic=el('img','')
 first.selectedIndex=c.look;second.selectedIndex=(c.look+1)%names.length;pic.style.width='100%'
 function view(i){pic.src='gallery/'+String(i+1).padStart(2,'0')+'.png'}
 first.onchange=()=>view(first.selectedIndex);second.onchange=()=>view(second.selectedIndex);view(first.selectedIndex)
 let flip=false;btn('Switch A / B',()=>{flip=!flip;view((flip?second:first).selectedIndex)})
 title('Actual-width preview and translation')
 note('Calibrate against the physical strip. Names here are temporary until you choose Save labels.')
 let sc=el('input','');sc.type='range';sc.min=.45;sc.max=2;sc.step=.01;sc.value=calibration
 let wrap=el('div','');wrap.style.overflow='auto';let sim=el('div','',wrap);sim.className='mock';sim.style.gap=c.gap+'px';sim.style.flexDirection=c.reverse?'row-reverse':'row'
 let limit=p==='Home'?16:c.limit,start=Math.floor(index/limit)*limit,ids=[p==='Home'?'hub':'home',...c.pins,...(p==='Home'?[]:['hub']),...(c.pages[p].length>limit?['back']:[]),...c.pages[p].slice(start,start+limit).filter(x=>!c.pins.includes(x)),...(c.pages[p].length>limit?['next']:[]),'edit'],labels=[]
 for(let id of ids){let a=c.actions[id],v=el('input','',sim);v.style.flex=a.w+' 1 0';v.style.fontSize=c.size+'px';v.title=showControlInfo(a);v.value=a.label;labels.push(v)}
 sc.oninput=()=>{calibration=+sc.value;sim.style.width=994*calibration+'px'};sc.oninput();sc.id='calibrate';bridge.postMessage('screenInfo')
 btn('Save labels',()=>change(()=>ids.forEach((id,i)=>c.actions[id].label=labels[i].value.slice(0,40))))
 title('Control map')
 for(let id of c.pages[p])note(c.actions[id].label+'   •   '+showControlInfo(c.actions[id]))
 btn('Print map',()=>bridge.postMessage('print'))
 }
 if(section==='Touch'){
 note('Choose a key in the editor before opening this section. Input features depend on the physical Touch Bar.')
 let a=c.actions[c.pages[p][index]]
 if(a){let hold=input('Hold duration for '+a.label+' (0 disables)','hold','number',a);hold.min=0;hold.max=4;hold.step=.1;hold.onchange=()=>change(()=>a.hold=Math.max(0,Math.min(4,+hold.value||0)))}
 note('Hold a volume or brightness key for six seconds of slider access. Use a second finger to freeze a drag when enabled.')
 }
 if(section==='Access'){
 btn('Four large targets',()=>change(()=>{p='Home';index=0;c.pages.Home=['m5','volume','brightness','clock']}))
 btn('Open live mirror',()=>bridge.postMessage('mirror'))
 input('Reduce motion','reduce','checkbox',c);input('Outline keys','contrast','checkbox',c)
 note('Set blank zone width and position in Layout. Use Tab, Space and arrows in the mirror. Some app shortcuts require Accessibility.')
 }
 if(section==='Devices')note('On Devices choose Output and Save volume to remember a level. The display picker moves Studio to a monitor. Quiet and Read restore earlier values. Accessory warnings depend on battery data provided by macOS.')
 if(section==='Time'){
 let zones=Intl.supportedValuesOf?.('timeZone')||['Europe/London','Asia/Tehran','America/New_York']
 zones=['UTC',...new Set([...prefs.zones,...zones])]
 input('First clock',0,'select',prefs.zones,zones);input('Second clock',1,'select',prefs.zones,zones)
 input('Work and rest minutes, separated by commas','series')
 note('Schedule → Minutes sets the duration. Choose Start, + Timer for a second countdown, or Sequence for the intervals above. Tap a queued timer to cancel it. A meeting with an HTTPS event URL can be joined in the last five minutes.')
 }
 if(section==='Color'){
 note('Use Playback → Open to pick a local podcast, audio file or video. Set a loop with Start and the From / To rails. Tap System to hand playback back to macOS. Create offers a screen sampler, palette and rhythm pads.')
 let x={a:'#92fadd',b:'#101016'};let a=input('Foreground','a','color',x),b=input('Background','b','color',x),out=note('')
 function contrast(){let lum=h=>h.slice(1).match(/../g).reduce((sum,z,i)=>{let n=parseInt(z,16)/255;return sum+[.2126,.7152,.0722][i]*(n<=.04045?n/12.92:((n+.055)/1.055)**2.4)},0)
 let l=lum(a.value),r=lum(b.value),ratio=(Math.max(l,r)+.05)/(Math.min(l,r)+.05)
 out.style.cssText='padding:20px;color:'+a.value+';background:'+b.value;out.textContent=ratio.toFixed(2)+' : 1   •   '+(ratio>=4.5?'✓ Normal text':'△ Increase contrast')}
 a.oninput=b.oninput=contrast;contrast()
 btn('Use foreground on selected key',()=>{if(c.pages[p][index])change(()=>c.actions[c.pages[p][index]].hex=a.value.slice(1))})
 }
 if(section==='Privacy'){
 input('Exclude app names or bundle IDs, comma separated','exclude')
 title('Local automation')
 input('Display name contains','displayName');input('Page on connection','displayPage','select',prefs,Object.keys(c.pages))
 input('Local time rules','schedule');note('Use 09:00=Focus,17:30=Home. Rules run on this Mac while it is awake.')
 let keys=Object.keys(c.actions).filter(k=>['media','app','folder','page'].includes(c.actions[k].kind))
 let select=choice('Add step',keys.map(k=>c.actions[k].label+'  ·  '+k))
 btn('Append',()=>{change(()=>{c.macro??=[];if(c.macro.length<12)c.macro.push(keys[select.selectedIndex])});openTools(section)})
 btn('Clear steps',()=>{change(()=>c.macro=[]);openTools(section)})
 for(let k of c.macro||[])note(c.actions[k].label+'  ·  '+c.actions[k].value)
 note('Preview and run on Privacy. Stop Automations cancels future RibbonBar steps. It cannot stop work in other apps.')
 title('Data and permissions')
 for(let t of ['No special permission • layouts, timers, notes, themes and local playback.','Accessibility • keyboard commands and reading or replacing the selection on request.','Calendar • free time and HTTPS meeting links from accessible events after consent.','Files • selected items and recent destinations. Media bookmarks are stored locally by path.','Clipboard • only on request. A manual clip lives in memory until cleared or expired.','Device controls • device names and levels, battery readings and display names. Microphone availability uses device metadata only.','Recent apps • running app paths in memory. Document titles are omitted from the strip. A saved task is stored locally.','Apple Shortcuts • the selected shortcut receives its name. Review the shortcut in Shortcuts before using it.'])note(t)
 }
 if(section==='Share'){
 note('Only built-in control IDs, color and width travel with the layout. Custom actions, text, file paths and shortcut bindings are omitted. Review before sharing.')
 let area=el('textarea','');area.rows=7;area.style.width='100%';let msg=note('')
 for(let [name,ids] of [['Export page',c.pages[p]],['Export selected control',c.pages[p].slice(index,index+1)]])btn(name,()=>{let data=shareData(ids);area.value=JSON.stringify(data);area.select();area.oninput();msg.textContent=data.buttons.length+' safe controls • copy this text to share.'})
 let pending=null,apply=btn('Import preview',()=>{if(!pending)return;change(()=>{p='Community';index=0;c.pages[p]=pending.map(a=>a.id);c.actions['@Community']={kind:'page',label:p,value:p,w:1,icon:'',color:1};for(let a of pending){c.actions[a.id].w=a.width;if(a.color)c.actions[a.id].hex=a.color}});$('tools').hidden=true})
 apply.disabled=true;area.oninput=()=>{pending=null;apply.disabled=true}
 btn('Check compatibility',()=>{area.oninput();try{pending=checkShare(area.value);msg.textContent='Compatible • replaces Community and updates shared key widths • '+pending.map(x=>c.actions[x.id].label).join(' · ');apply.disabled=false}catch(e){msg.textContent=e.message}})
 }
 if(section==='Recovery'){
 note('Animation budget • up to '+prefs.fps+' frames per second for animated keys. Static designs use fewer updates. This is a redraw limit, not a wattage measurement.')
 note('The menu bar offers Safe Mode and Reconnect. Restore keeps the last three saved versions. If macOS cannot see the hardware, shut down, turn on and run Apple Diagnostics if it persists.')
 btn('Review diagnostic report',()=>bridge.postMessage('status'))
 }
}
act('workbench',()=>openTools());act('backEditor',()=>{$('tools').hidden=true;draw()})
act('saveTools',()=>bridge.postMessage({cfg:c,page:p}))

