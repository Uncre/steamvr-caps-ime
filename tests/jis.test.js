const assert = require("node:assert/strict");
const fs = require("node:fs");
const source = '"use strict";\n' + fs.readFileSync("adapter/jis.js","utf8");
const render = new Function("K","Y",source);
const keyboard = { props:{capsImeStatus:{bIsOpen:true,sOverlayKey:"system.desktop.1"}},
    WithEmojiStore(fn){this.emojiReady=true;fn()}, BIsVR:()=>true,state:{layoutState:0},setState(p){Object.assign(this.state,p)} };
const messages=[];
const hooks = {useRef:()=>({current:(...args)=>messages.push(args)}),
    useState:x=>[x,()=>{}],useEffect:()=>{}};
const jsx = (type,props)=>typeof type==="function"?type(props):props;
const view = ()=>render.call(keyboard,hooks,{jsx});
const click = button=>button.onPointerDown({button:0,stopPropagation(){},preventDefault(){},currentTarget:{}});
const closed=view().children;
click(closed.at(-1));
const open=view().children;
assert.deepEqual(open.slice(0,closed.length-1).map(x=>x.style),closed.slice(0,-1).map(x=>x.style));
assert.equal(open.length-closed.length,17);
assert.equal(open.at(-1).children,"◀");
assert.equal(closed.at(-1).children,"▶");
for(const key of open.slice(0,-1)) {
    click(key);
    key.onPointerUp();
}
const codes=messages.filter(([action])=>["tap","down"].includes(action)).map(m=>m[1]);
assert.equal(codes.length,new Set(codes).size);
for (const n of [29,285,328,331,333,336,284,347,41,58,121,123,112,115,125]) assert(codes.includes(n));
assert.equal(keyboard.emojiReady,true);
assert.equal(keyboard.state.layoutState,2);
assert.equal(view(),undefined);
keyboard.state.layoutState=0;
keyboard.props.capsImeStatus.sOverlayKey="game";
assert.equal(view(),undefined);
console.log("PASS:",codes.length,"physical keys, emoji, drawer and desktop scope");

keyboard.props.capsImeStatus.sOverlayKey="valve.steam.gamepadui.main";
const steam=[];
keyboard.TypeKeyInternal=e=>steam.push(e.strKey);
const count=messages.length;
const menu=view().children;
click(menu.find(k=>k.children==="A"));
click(menu.find(k=>k.children==="Ctrl"));
assert.deepEqual(steam,["a"]);
assert.equal(messages.length,count);
keyboard.props.bVRFloatingKeyboard=true;
keyboard.props.capsImeStatus.bIsOpen=false;
assert.equal(view().children.length,open.length);
keyboard.props.capsImeStatus.bIsOpen=true;
async function checkSession() {
    let cleanup, heartbeat, finish, state;
    const paths=[];
    const ref={};
    const mount=new Function("K","Y","window","setInterval","clearInterval","fetch",
        source);
    keyboard.props.capsImeStatus.sOverlayKey="system.desktop";
    delete keyboard.CapsJis;
    const ui=mount.call(keyboard,{
        useRef:x=>x===null?ref:{current:x},
        useState:x=>[x,v=>{state=v}],
        useEffect:fn=>{cleanup=fn()}
    },{jsx},{addEventListener(){},removeEventListener(){}},fn=>{heartbeat=fn},()=>{},
    async (url,options)=>{
        assert.equal(options.headers["X-SteamVR-Caps-IME"],"4");
        assert.equal(options.method,"POST");
        paths.push(url.split("/jis/")[1].split("/"));
        return {ok:paths.length!==2,json:async()=>({once:0,lock:0})};
    });
    finish=()=>new Promise(resolve=>setImmediate(resolve));
    await finish();
    click(ui.children.find(k=>k.children==="Ctrl"));
    click(ui.children.find(k=>k.children==="A"));
    await finish();
    assert(state.error);
    heartbeat();
    await finish();
    cleanup();
    await finish();
    assert.deepEqual(paths.map(x=>x.slice(1,3)),[["1","open"],["2","down"],["1","open"],["2","close"]]);
    assert.notEqual(paths[0][0],paths[2][0]);
    assert.equal(ref.current,null);
    console.log("PASS: reconnect without replaying queued input");
}
checkSession().catch(error=>{console.error(error);process.exitCode=1});
