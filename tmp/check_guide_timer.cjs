const fs=require('fs');
for(const name of ['OurPresenetationRAB.html','OurPresenetationRAB_Dark.html']){
 const source=fs.readFileSync(name,'utf8');
 const code=source.match(/function timerRender\(\)\{[^\n]+/)[0];
 let seconds=0;
 const button={textContent:'',classList:{toggle(){}},setAttribute(){}};
 const render=new Function('elapsedNow','$','running',code+';return timerRender;')(()=>seconds,()=>button,true);
 for(const [time,expected] of [[0,'07:00'],[419,'00:01'],[420,'Q&A 03:00'],[599,'Q&A 00:01'],[600,'Q&A 00:00']]){
  seconds=time;render();
  if(button.textContent!==expected)throw Error(name+' at '+time+': '+button.textContent);
 }
 console.log(name+': 7-minute pitch / 3-minute Q&A boundary checks passed.');
}
