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
function legends(state,desktop=true,menuCaps=false) {
    const values=[false,state,menuCaps];
    const mock={...hooks,useState:()=>[values.shift(),()=>{}]};
    const instance={...keyboard,CapsJis:undefined,props:{capsImeStatus:{
        bIsOpen:true,sOverlayKey:desktop?"system.desktop":"valve.steam.gamepadui.main"
    }}};
    return render.call(instance,mock,{jsx}).children.map(k=>k.children);
}
const normal=legends({});
const pairs=normal.map((value,i)=>Array.isArray(value)?i:-1).filter(i=>i>=0);
assert.equal(pairs.length,21);
for(const desktop of [true,false]) for(const caps of [false,true]) for(const mode of ["off","once","lock"]) {
    const shifted=mode!=="off";
    const labels=legends({leds:desktop&&caps?1:0,[mode]:4},desktop,caps);
    for(const c of "abcdefghijklmnopqrstuvwxyz") {
        assert.equal(labels[normal.indexOf(c)],caps!==shifted?c.toUpperCase():c);
    }
    for(const i of pairs) {
        const [main,sub]=labels[i];
        assert.equal(main.children,normal[i][+shifted].children);
        assert.equal(sub.children,normal[i][+!shifted].children);
        assert(parseInt(main.style.fontSize)>parseInt(sub.style.fontSize));
        assert.notEqual(main.style.color,sub.style.color);
    }
    assert.equal(labels[pairs[0]][0].children,shifted?"!":"1");
    assert(labels.includes("0") && labels.includes("半角/\n全角"));
}
console.log("PASS: desktop and menu Caps, one-shot and locked Shift, 26 letters and 21 symbol pairs");
const closed=view().children;
const width=k=>parseFloat(k.style.width.slice(5))*24/100;
const bs=closed.find(k=>k.children==="BS");
assert.equal(width(bs),2);
assert.equal(parseFloat(bs.style.left)*24/100,13);
const half=closed.findIndex(k=>k.children.startsWith("半角"));
assert.equal(width(closed[half]),1);
for(const k of closed.slice(half+1,half+14)) assert(Math.abs(width(k)-12/13)<1e-8);
for(const overlay of ["steam.overlay.1009850","co.raphii.oyasumivr:MainDashboard","system.desktop.2"]) {
    keyboard.props.capsImeStatus.sOverlayKey=overlay;
    assert.equal(view().children.length,closed.length);
}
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
click(menu.find(k=>k.children==="a"));
assert.equal(messages[count][0],"consume");
messages[count][2]({once:4});
assert.deepEqual(steam,["A"]);
for (const [label,code] of [["Ctrl",29],["Win",347],["Alt",56],["Shift",42]]) {
    const key=menu.find(k=>k.children===label);
    click(key);
    key.onPointerUp();
    assert.deepEqual(messages.slice(-2),[["down",code],["up",code]]);
}
click(menu.find(k=>k.children==="Num"));
assert.deepEqual(messages.at(-1),["tap",69]);
for(const overlay of ["co.raphii.oyasumivr:MainDashboard","steam.overlay.1009850"]) {
    keyboard.props.capsImeStatus.sOverlayKey=overlay;
    const app=view().children;
    click(app.find(k=>k.children==="a"));
    assert.equal(messages.at(-1)[0],"consume");
    messages.at(-1)[2]({once:0,lock:0});
}
assert.deepEqual(steam,["A","a","a"]);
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
    const host={addEventListener(){},removeEventListener(){}};
    const rerender=()=>mount.call(keyboard,{
        useRef:x=>x===null?ref:{current:x},
        useState:x=>[x,v=>{state=v}],
        useEffect:fn=>{cleanup=fn()}
    },{jsx},host,fn=>{heartbeat=fn},()=>{},
    async (url,options)=>{
        assert.equal(options.headers["X-SteamVR-Caps-IME"],"4");
        assert.equal(options.method,"POST");
        paths.push(url.split("/jis/")[1].split("/"));
        return {ok:paths.length!==2,json:async()=>({once:0,lock:0})};
    });
    const ui=rerender();
    finish=()=>new Promise(resolve=>setImmediate(resolve));
    await finish();
    click(ui.children.find(k=>k.children==="Ctrl"));
    click(ui.children.find(k=>k.children==="a"));
    await finish();
    assert(state.error);
    heartbeat();
    await finish();
    cleanup();
    keyboard.props.capsImeStatus.sOverlayKey="valve.steam.gamepadui.main";
    rerender();
    await new Promise(resolve=>setTimeout(resolve,340));
    assert.equal(paths.length,3);
    cleanup();
    await new Promise(resolve=>setTimeout(resolve,340));
    assert.deepEqual(paths.map(x=>x.slice(1,3)),[["1","open"],["2","down"],["1","open"],["2","close"]]);
    assert.notEqual(paths[0][0],paths[2][0]);
    assert.equal(ref.current,null);
    assert.equal(host.capsImeStream,undefined);
    console.log("PASS: reconnect without replaying queued input");
}
checkSession().catch(error=>{console.error(error);process.exitCode=1});
