/* SteamVR Caps IME v3 */
/* Desktop JIS protocol 4. Inserted at the beginning of render(). */
{
    const status = this.props.capsImeStatus;
    const overlay = status?.sOverlayKey || "";
    const desktop = !!status?.bIsOpen && /^system\.desktop(?:\.\d+)?$/.test(overlay);
    const menu = /^valve\.steam\.gamepadui\.(?:main|mainmenu|bar|barpopup|frame\.menu)(?:\.|$)/.test(overlay)
        || /^(?:steam\.overlay\.\d+|co\.raphii\.oyasumivr:MainDashboard)$/.test(overlay)
        || (!overlay && [1009850,2538150].includes(status?.unAppID))
        || (!overlay && !status?.unAppID) || status?.bDispatchEventsToSteamVR === false;
    // A hidden VR keyboard stays mounted between dashboard tabs. Keep the JIS
    // surface mounted but never leave the desktop input session active.
    if (this.BIsVR() && (desktop || menu || (!status?.bIsOpen && this.props.bVRFloatingKeyboard))
        && this.state.layoutState === 0) {
        this.CapsJis ??= ({desktop, open, overlay}) => {
            const [pad, setPad] = K.useState(!!this.capsPad);
            const [state, update] = K.useState({});
            const bridge = K.useRef(null);
            const [menuCaps, setMenuCaps] = K.useState(false);
            const steamKey = (label,code,snapshot) => {
                // Let Steam route the character to the overlay, never to the
                // foreground Windows window. Modifier state comes from the helper.
                const current = this.props.capsImeStatus;
                if (!current?.bIsOpen || (current.sOverlayKey || "") !== overlay) return;
                const menuShift = !!((snapshot.once | snapshot.lock) & 4);
                const num = !!(snapshot.leds & 2) !== menuShift;
                const navigation = {71:"Home",72:"ArrowUp",73:"PageUp",75:"ArrowLeft",76:null,
                    77:"ArrowRight",79:"End",80:"ArrowDown",81:"PageDown",82:"Insert",83:"Delete"};
                if (!num && Object.hasOwn(navigation,code)) {
                    const name = navigation[code];
                    if (name) this.TypeKeyInternal({strKey:name,strShifted:true});
                    return;
                }
                const names = {1:"Escape",14:"Backspace",15:"Tab",28:"Enter",57:" ",284:"Enter",
                    328:"ArrowUp",331:"ArrowLeft",333:"ArrowRight",336:"ArrowDown",339:"Delete",
                    55:"*",74:"-",78:"+",309:"/"};
                const parts=label.split("\n");
                let text=names[code] ?? (menuShift && parts[1] || parts[0]);
                if (!names[code] && (text.length!==1 || code===41 || code===112)) return;
                if (/^[A-Z]$/.test(text) && menuCaps===!!menuShift) text=text.toLowerCase();
                if (code===125 && !menuShift) text="\\";
                this.TypeKeyInternal({strKey:text,strShifted:true});
            };
            K.useEffect(() => {
                if (!open) return;
                // Steam can unmount the keyboard briefly while changing tabs.
                // Share one ordered stream until the keyboard actually closes.
                const owner = window;
                const connect = () => {
                    let active=true, seq=0, queue=Promise.resolve(), session, failed=false;
                    const stream = {listeners:new Set(), state:{}, pad:!!this.capsPad};
                    const publish = data => {
                        stream.state = data;
                        for (const listener of stream.listeners) listener(data);
                    };
                    const send = (op,code=0,deliver) => {
                        if (failed || !active) return;
                        if (op==="sync") stream.pad=!!code;
                        const id=session;
                        const path=[id,++seq,op,code].join("/");
                        queue=queue.then(async () => {
                            if (id!==session || failed) return;
                            const response=await fetch("http://127.0.0.1:27391/jis/"+path,{
                                method:"POST",headers:{"X-SteamVR-Caps-IME":"4"},
                                signal:AbortSignal.timeout(1200)
                            });
                            if (!response.ok) throw Error(response.status);
                            const data=await response.json();
                            if (active) {
                                deliver?.(stream.state);
                                publish(data);
                            }
                        }).catch(() => {
                            if (active && id===session) {
                                failed=true;
                                publish({error:true});
                            }
                        });
                    };
                    const begin=()=>{
                        seq=0;
                        session=crypto.randomUUID().replaceAll("-","");
                        failed=false;
                        send("open",+stream.pad);
                    };
                    stream.send=send;
                    begin();
                    const timer=setInterval(()=>failed?begin():send("sync",+stream.pad),250);
                    stream.close=()=>{
                        if (!active) return;
                        clearInterval(timer);
                        clearTimeout(stream.pending);
                        window.removeEventListener("pagehide",stream.close);
                        send("close");
                        active=false;
                        if(owner.capsImeStream===stream) delete owner.capsImeStream;
                    };
                    window.addEventListener("pagehide",stream.close);
                    return stream;
                };
                const stream=owner.capsImeStream ??= connect();
                clearTimeout(stream.pending);
                stream.listeners.add(update);
                bridge.current=stream.send;
                setPad(this.capsPad=stream.pad);
                update(stream.state);
                return ()=>{
                    bridge.current=null;
                    stream.listeners.delete(update);
                    if (!stream.listeners.size) {
                        if (this.state.layoutState!==0) stream.close();
                        else stream.pending=setTimeout(stream.close,300);
                    }
                };
            }, [open]);
            // Keep legends separate from the JIS labels used for input.
            const shifted = !!((state.once | state.lock) & 4);
            const caps = desktop ? !!(state.leds & 1) : menuCaps;
            const legend = (label,lock) => {
                if (/^[A-Z]$/.test(label)) return caps !== shifted ? label : label.toLowerCase();
                if (!/^.\n.$/.test(label)) return (lock ? "🔒" : "") + label;
                const [plain,alternate] = label.split("\n");
                const glyph = (text,primary) => Y.jsx("span",{
                    style:{
                        display:"block", pointerEvents:"none", lineHeight:"1.05",
                        fontSize:primary?"16px":"11px", fontWeight:primary?600:500,
                        color:primary?"#e1f6ff":"#a5b4c5"
                    },children:text
                },primary?"primary":"secondary");
                return [glyph(shifted?alternate:plain,true),glyph(shifted?plain:alternate,false)];
            };
            const keys = [];
            const key = (x,y,w,h,label,code,bit=0) => {
                const lock = state.lock & bit;
                const once = state.once & bit;
                const tab = code === "pad";
                const led = code===58 ? caps : state.leds & ({69:2,70:4}[code]||0);
                const accent = code===28 || code===57 || [328,331,333,336].includes(code);
                const compact = label.length>4 || (w===1 && label.length>=4);
                const fontSize = code===112 ? 8 : code===123 || code===121 ? 9 : compact ? 10 : label.length>1 ? 12 : 16;
                const style = {
                    position:"absolute", boxSizing:"border-box",
                    left:(x*100/24)+"%", top:(y*100/6.5)+"%",
                    width:"calc("+w*100/24+"% - 3px)", height:"calc("+h*100/6.5+"% - 3px)",
                    padding:0, margin:0, border:0, borderRadius:"4px", whiteSpace:"pre", overflow:"hidden", wordBreak:"keep-all", textIndent:0, letterSpacing:0,
                    font:"600 "+fontSize+"px/1.1 'Segoe UI','Yu Gothic UI',sans-serif",
                    color:lock||once?"#101b28":"#e1f6ff",
                    background:lock?"#ffa547":once?"#69e1ff":led?"#157451":tab?"#14749a":accent?"#12516a":bit?"#354c61":"#263a50",
                    touchAction:"none", userSelect:"none"
                };
                if(code===123 || code===112 || code===121) {
                    style.fontSize=fontSize+"px";
                    style.lineHeight="1.12";
                }
                if(code===28) style.clipPath="polygon(0 0,100% 0,100% 100%,17% 100%,17% 50%,0 50%)";
                const down = e => {
                    e.stopPropagation();
                    e.preventDefault();
                    if (!open || e.button !== 0) return;
                    if (tab) {
                        this.capsPad = !pad;
                        setPad(!pad);
                        bridge.current?.("sync", +!pad);
                    } else if (code === "emoji") {
                        this.WithEmojiStore(() => this.setState({layoutState:2,curEmojiCategoryIndex:0}));
                    } else {
                        if (!desktop && !bit && code!==69 && code!==70) {
                            if (code===58) setMenuCaps(!menuCaps);
                            else bridge.current?.("consume",0,snapshot=>steamKey(label,code,snapshot));
                            return;
                        }
                        e.currentTarget.setPointerCapture?.(e.pointerId);
                        bridge.current?.(bit?"down":"tap",code);
                    }
                };
                keys.push(Y.jsx("button",{type:"button",style,children:legend(label,lock),
                    onPointerDown:down,
                    onPointerUp:()=>bit && bridge.current?.("up",code),
                    onPointerCancel:()=>bit && bridge.current?.("cancel",code),
                    onPointerEnter:e=>e.currentTarget.style.filter="brightness(1.65)",
                    onPointerLeave:e=>e.currentTarget.style.filter=""
                },x+"-"+y));
            }
            function row(y,x,items) {
                for (const [label,code,w=1,h=1,bit=0] of items) {
                    key(x,y,w,h,label,code,bit);
                    x+=w;
                }
            }
            function letters(text,start) {
                return [...text].map((letter,i)=>[letter,start+i]);
            }
            row(0,0,[["Esc",1]]);
            for(let i=0;i<12;i++) key(1.6+i+Math.floor(i/4)*.65,0,1,1,"F"+(i+1),i<10?59+i:77+i);
            row(0,15.5,[["PrtSc",311],["ScrLk",70],["Pause",325]]);
            key(0,1.5,1,1,"半角/\n全角",41);
            const numberRow = [...Array.from("1234567890",(c,i)=>
                [i===9?c:c+"\n"+"!\"#$%&'()"[i],2+i]),["-\n=",12],["^\n~",13],["¥\n|",125]];
            row(1.5,1,numberRow.map(([label,code])=>[label,code,12/13]));
            key(13,1.5,2,1,"BS",14);
            row(2.5,0,[["Tab",15,1.5],...letters("QWERTYUIOP",16),["@\n\x60",26],["[\n{",27]]);
            key(13.5,2.5,1.5,2,"Enter",28);
            row(3.5,0,[["Caps",58,1.75],...letters("ASDFGHJKL",30),[";\n+",39],[":\n*",40],["]\n}",43]]);
            row(4.5,0,[["Shift",42,2.25,1,4],...letters("ZXCVBNM",44),[",\n<",51],[".\n>",52],
                ["/\n?",53],["\\\n_",115],["Shift",54,1.75,1,4]]);
            row(5.5,0,[["Ctrl",29,1.5,1,1],["Win",347,1.25,1,8],["Alt",56,1.25,1,2],["無変換",123,1.125],
                ["Space",57,3.625],["変換",121],["カタカナ\nひらがな\nローマ字",112,1.25],["☺","emoji",1.25],
                ["Menu",349,1.25],["Ctrl",285,1.5,1,1]]);
            row(1.5,15.5,[["Ins",338],["Home",327],["PgUp",329]]);
            row(2.5,15.5,[["Del",339],["End",335],["PgDn",337]]);
            key(16.5,4.5,1,1,"↑",328);
            row(5.5,15.5,[["←",331],["↓",336],["→",333]]);
            if(pad) {
                row(1.5,19,[["Num",69],["/",309],["×",55],["−",74]]);
                row(2.5,19,[["7",71],["8",72],["9",73],["+",78,1,2]]);
                row(3.5,19,[["4",75],["5",76],["6",77]]);
                row(4.5,19,[["1",79],["2",80],["3",81],["Enter",284,1,2]]);
                row(5.5,19,[["0",82,2],[".",83]]);
            }
            key(pad?23:18.5,0,1,6.5,state.error?"!":pad?"◀":"▶","pad");
            return Y.jsx("div",{style:{position:"fixed",inset:0,zIndex:9999,
                background:"linear-gradient(to right,#111c29 "+(pad?100:81.25)+"%,transparent 0)"},children:keys});
        };
        return Y.jsx(this.CapsJis,{desktop,open:!!status?.bIsOpen,overlay});
    }
}
