"use client";

import Link from "next/link";
import { useEffect, useRef, useState } from "react";
import { site } from "@/lib/site";
import { LightRays } from "@/components/light-rays";

function RibbonCanvas() {
  const ref = useRef<HTMLCanvasElement>(null);
  const fallbackRef = useRef<HTMLCanvasElement>(null);
  useEffect(() => {
    const canvas = ref.current;
    const fallbackCanvas = fallbackRef.current;
    if (!canvas || !fallbackCanvas) return;
    const fallbackContext = fallbackCanvas.getContext("2d");
    const gl = canvas.getContext("webgl", { alpha: true, antialias: false });
    let raf = 0;
    let start = 0;
    let fallback = false;
    let program: WebGLProgram | null = null;
    let buffer: WebGLBuffer | null = null;
    let resize = () => {};
    if (gl) {
      const vertex = "attribute vec2 p; void main(){gl_Position=vec4(p,0.0,1.0);}";
      const fragment = "precision mediump float; uniform vec2 r; uniform float t; void main(){vec2 uv=gl_FragCoord.xy/r; float x=uv.x; float y=uv.y; float a=0.0; vec3 c=vec3(0.0); for(int i=0;i<3;i++){float k=float(i); float wave=0.5+0.12*sin(x*5.0+t*(0.24+k*0.07)+k*2.1)+0.035*sin(x*13.0-t*.22+k); float d=abs(y-wave); float band=1.0-smoothstep(.008,.055,d); float glow=exp(-d*18.0)*.22; vec3 col=i==0?vec3(.38,.40,.95):(i==1?vec3(.48,.25,.82):vec3(.10,.62,.72)); c+=col*(band*.65+glow); a+=band*.45+glow;} float vignette=smoothstep(0.0,.2,x)*smoothstep(0.0,.2,1.0-x); gl_FragColor=vec4(c*vignette,clamp(a,0.0,.88));}";
      const compile = (type:number, source:string) => { const shader=gl.createShader(type); if(!shader) return null; gl.shaderSource(shader,source); gl.compileShader(shader); if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS)){gl.deleteShader(shader);return null;} return shader; };
      const vs=compile(gl.VERTEX_SHADER,vertex), fs=compile(gl.FRAGMENT_SHADER,fragment);
      if(vs&&fs){
        program=gl.createProgram();
        if(program){
          gl.attachShader(program,vs);
          gl.attachShader(program,fs);
          gl.linkProgram(program);
          if(!gl.getProgramParameter(program,gl.LINK_STATUS)){
            gl.deleteProgram(program);
            program=null;
          }
        }
      }
      if(vs)gl.deleteShader(vs);
      if(fs)gl.deleteShader(fs);
      if(program){
        buffer=gl.createBuffer();
        if(buffer){
          gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
          gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([-1,-1,1,-1,-1,1,-1,1,1,-1,1,1]),gl.STATIC_DRAW);
          gl.useProgram(program);
          const loc=gl.getAttribLocation(program,"p");
          gl.enableVertexAttribArray(loc);
          gl.vertexAttribPointer(loc,2,gl.FLOAT,false,0,0);
          resize=()=>{const d=Math.min(window.devicePixelRatio||1,1.7);canvas.width=Math.floor(canvas.clientWidth*d);canvas.height=Math.floor(canvas.clientHeight*d);gl.viewport(0,0,canvas.width,canvas.height);};
        } else {
          gl.deleteProgram(program);
          program=null;
          fallback=true;
        }
      } else fallback=true;
    } else fallback=true;
    const drawFallback=(time:number)=>{const ctx=fallbackContext;if(!ctx)return;const d=Math.min(window.devicePixelRatio||1,1.5);const w=fallbackCanvas.clientWidth,h=fallbackCanvas.clientHeight;if(fallbackCanvas.width!==Math.floor(w*d)||fallbackCanvas.height!==Math.floor(h*d)){fallbackCanvas.width=Math.floor(w*d);fallbackCanvas.height=Math.floor(h*d);}ctx.setTransform(d,0,0,d,0,0);ctx.clearRect(0,0,w,h);const colors=["#6366f1","#8b5cf6","#06b6d4"];colors.forEach((color,i)=>{ctx.beginPath();for(let x=0;x<=w;x+=3){const y=h*(.5+.12*Math.sin(x/w*5+time*.00024+i*2.1)+.035*Math.sin(x/w*13-time*.00022+i));if(x===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);}ctx.strokeStyle=color;ctx.globalAlpha=.48;ctx.lineWidth=Math.max(9,w*.012);ctx.lineCap="round";ctx.shadowBlur=24;ctx.shadowColor=color;ctx.stroke();});ctx.globalAlpha=1;ctx.shadowBlur=0;};
    const draw=(now:number)=>{if(!start)start=now;const time=(now-start)/1000;if(fallback){drawFallback(now);}else if(gl&&program){gl.clearColor(0,0,0,0);gl.clear(gl.COLOR_BUFFER_BIT);gl.useProgram(program);gl.uniform2f(gl.getUniformLocation(program,"r"),canvas.width,canvas.height);gl.uniform1f(gl.getUniformLocation(program,"t"),time);gl.drawArrays(gl.TRIANGLES,0,6);}raf=requestAnimationFrame(draw);};
    resize(); const observer=new ResizeObserver(()=>{resize();});observer.observe(canvas);observer.observe(fallbackCanvas);raf=requestAnimationFrame(draw);
    return()=>{cancelAnimationFrame(raf);observer.disconnect();if(gl){if(buffer)gl.deleteBuffer(buffer);if(program)gl.deleteProgram(program);}};
  },[]);
  return <><canvas ref={fallbackRef} className="ribbon-canvas" aria-hidden="true"/><canvas ref={ref} className="ribbon-canvas" aria-hidden="true"/></>;
}

function MiniCanvas({ kind }: { kind: number }) {
  const ref=useRef<HTMLCanvasElement>(null);
  useEffect(()=>{const c=ref.current;if(!c)return;const ctx=c.getContext("2d");if(!ctx)return;let raf=0;let start=0;const draw=(now:number)=>{if(!start)start=now;const t=(now-start)/1000,w=c.clientWidth,h=c.clientHeight,d=Math.min(devicePixelRatio||1,1.5);if(c.width!==w*d||c.height!==h*d){c.width=w*d;c.height=h*d;}ctx.setTransform(d,0,0,d,0,0);ctx.clearRect(0,0,w,h);ctx.strokeStyle="rgba(255,255,255,.72)";ctx.fillStyle="rgba(255,255,255,.72)";ctx.lineWidth=1.2;
    if(kind===0){ctx.beginPath();for(let x=0;x<w;x+=2){const y=h/2+Math.sin(x*.075-t*2)*Math.sin(x*.018)*h*.3;if(x===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);}ctx.stroke();}
    if(kind===1){for(let x=0;x<18;x++){const a=.12+.7*(.5+.5*Math.sin(t*1.4+x*.8));ctx.globalAlpha=a;ctx.fillRect(x*(w/18),h*.2,(w/18)-3,h*.6);}ctx.globalAlpha=1;}
    if(kind===2){for(let n=0;n<4;n++){ctx.globalAlpha=.25+n*.18;ctx.beginPath();for(let x=0;x<w;x+=3){const y=12+n*13+Math.sin(x*.025+t*(.6+n*.22))*5;if(x===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);}ctx.stroke();}ctx.globalAlpha=1;}
    if(kind===3){ctx.globalAlpha=.55;ctx.beginPath();ctx.arc(w/2,h/2,Math.min(h*.36,28),0,Math.PI*2);ctx.stroke();ctx.globalAlpha=1;ctx.beginPath();ctx.arc(w/2,h/2,Math.min(h*.36,28),t*1.5,t*1.5+1.5);ctx.stroke();ctx.beginPath();ctx.arc(w/2,h/2,2,0,Math.PI*2);ctx.fill();}
    raf=requestAnimationFrame(draw);};raf=requestAnimationFrame(draw);return()=>cancelAnimationFrame(raf);},[kind]);
  return <canvas ref={ref} className="engine-canvas" aria-hidden="true"/>;
}

function Spectrum() {
  const ref=useRef<HTMLCanvasElement>(null);
  useEffect(()=>{const c=ref.current;if(!c)return;const ctx=c.getContext("2d");if(!ctx)return;let raf=0,start=0,active=true;const observer=new IntersectionObserver(([entry])=>{active=entry.isIntersecting;if(active&&!raf)raf=requestAnimationFrame(draw);});observer.observe(c);
    const draw=(now:number)=>{raf=0;if(!active)return;if(!start)start=now;const w=c.clientWidth,h=c.clientHeight,d=Math.min(devicePixelRatio||1,1.5);if(c.width!==w*d||c.height!==h*d){c.width=w*d;c.height=h*d;}ctx.setTransform(d,0,0,d,0,0);ctx.clearRect(0,0,w,h);const count=72,gap=3,bw=(w-gap*(count-1))/count,t=(now-start)/1000;for(let i=0;i<count;i++){const envelope=Math.sin((i/(count-1))*Math.PI);let value=10+envelope*(.25+.55*(.5+.5*Math.sin(i*.37+t*1.4)))*(h*.76);if(i>=12&&i<=31)value=Math.max(value,h*.56);const x=i*(bw+gap),selected=i>=12&&i<=31;ctx.fillStyle=selected?"#6366f1":"rgba(255,255,255,.19)";ctx.fillRect(x,h-value,bw,value);}ctx.strokeStyle="rgba(99,102,241,.9)";ctx.lineWidth=1;ctx.strokeRect(11*(bw+gap)-4,h*.19,21*(bw+gap)+4,h*.68);raf=requestAnimationFrame(draw);};raf=requestAnimationFrame(draw);return()=>{active=false;cancelAnimationFrame(raf);observer.disconnect();};},[]);
  return <canvas ref={ref} className="spectrum-canvas" aria-label="Animated frequency spectrum with a selected band"/>;
}

const engines=[
  ["01","Adaptive runtime","A responsive execution layer designed around clear, predictable boundaries."],
  ["02","Intelligent workflows","Python-first foundations for model tools, automation, and orchestration."],
  ["03","Native systems","C17 and C++20 components built with testing and diagnostics in mind."],
  ["04","Security architecture","Zero-trust principles and cryptographic agility guide the platform design."]
];
const questions=[
  ["Can I install NEXORA today?","Not yet. Official installation packages are not published. The download page will be updated when verified release artifacts are available."],
  ["Which technologies are used?","The current project uses C17, C++20, Python, and TypeScript across its native foundations and developer experience."],
  ["Is post-quantum security already complete?","No. Post-quantum readiness is part of the architecture direction. Individual capability probes and design work do not mean production-ready cryptography or certification."],
  ["How can I contribute?","Explore the source repository, review the project guidance, and open a focused issue or pull request."]
];

export function HomepageExperience(){
  const [intro,setIntro]=useState(true);
  const [copied,setCopied]=useState(false);
  useEffect(()=>{const reduced=window.matchMedia("(prefers-reduced-motion: reduce)").matches;if(reduced){setIntro(false);return;}const a=window.setTimeout(()=>setIntro(false),2150);return()=>window.clearTimeout(a);},[]);
  async function copyCommand(){try{await navigator.clipboard.writeText("git clone "+site.repository);setCopied(true);window.setTimeout(()=>setCopied(false),1800);}catch{setCopied(false);}}
  return <>
    {intro&&<div className="nexora-intro" aria-hidden="true"><span>one ecosystem. endless possibilities.</span></div>}
    <section className="editorial-hero">
      <RibbonCanvas/><LightRays raysColor="#f0f1f7" raysSpeed={0.38} lightSpread={0.78} rayLength={1.75} mouseInfluence={0.08} noiseAmount={0.012} distortion={0.025}/><div className="hero-veil"/>
      <div className="editorial-container hero-inner">
        <div className="hero-meta-line"><span>INDEPENDENT OPEN-SOURCE PROJECT</span><span>EST. 2025 — BUILDING IN PUBLIC</span></div>
        <div className="hero-copy-editorial"><div className="mono-eyebrow"><i/> A DEVELOPER ECOSYSTEM IN PROGRESS</div>
          <h1>Build beyond<br/><em>the ordinary.</em></h1>
          <p>One Command. One Workspace. One AI Ecosystem. A unified direction for native engineering, intelligent workflows, and secure developer foundations.</p>
          <div className="editorial-actions"><Link href="/docs" className="silver-button">Explore the platform <span>↗</span></Link><Link href="/developers" className="quiet-link">Meet the developer hub <span>↗</span></Link></div>
        </div>
        <div className="hero-bottom-meta"><span>01 / THE PLATFORM</span><span>MODULAR BY DESIGN · OPEN BY NATURE</span><span>SCROLL TO EXPLORE ↓</span></div>
      </div>
    </section>
    <div className="editorial-ticker"><div> NATIVE SYSTEMS <b>✳</b> AI WORKFLOWS <b>✳</b> DEVELOPER EXPERIENCE <b>✳</b> CRYPTOGRAPHIC AGILITY <b>✳</b> OPEN SOURCE <b>✳</b> NATIVE SYSTEMS <b>✳</b> AI WORKFLOWS <b>✳</b> </div></div>
    <section className="editorial-section" id="engine"><div className="editorial-container"><div className="band-heading"><div><div className="mono-eyebrow">01 · THE ENGINE</div><h2>Built from<br/><em>first principles.</em></h2></div><p>NEXORA brings together native foundations, developer tooling, and intelligent workflows. Each layer is designed to remain understandable, testable, and independently evolvable.</p></div>
      <div className="engine-grid">{engines.map((item,i)=><article className="engine-tile" key={item[0]}><MiniCanvas kind={i}/><div className="tile-index">{item[0]} / FOUNDATION</div><h3>{item[1]}</h3><p>{item[2]}</p></article>)}</div>
    </div></section>
    <section className="spectrum-section"><div className="editorial-container"><div className="band-heading"><div><div className="mono-eyebrow">02 · SYSTEM SIGNAL</div><h2>See every layer.<br/><em>Keep control.</em></h2></div><p>A live visualization of signal isolation: one selected band, clearly marked, while the surrounding spectrum remains visible. A visual metaphor for NEXORA’s modular approach.</p></div>
      <div className="spectrum-panel"><Spectrum/><div className="spectrum-caption"><span>LIVE SPECTRUM / SELECTED BAND</span><span><b>●</b> BAND 12–31 · 2.4 kHz</span></div></div>
    </div></section>
    <section className="editorial-stats"><div className="editorial-container stats-grid"><div><strong>C<span>17</span></strong><small>NATIVE LANGUAGE STANDARD</small></div><div><strong>C<span>++20</span></strong><small>SYSTEMS DEVELOPMENT</small></div><div><strong>PY<span>THON</span></strong><small>AI & AUTOMATION LAYER</small></div><div><strong>OPEN</strong><small>OPEN-SOURCE DIRECTION</small></div></div></section>
    <section className="editorial-section code-section"><div className="editorial-container"><div className="band-heading"><div><div className="mono-eyebrow">03 · GET THE SOURCE</div><h2>Start with one<br/><em>command.</em></h2></div><p>Explore the code, inspect the architecture, and follow development directly from the repository. The project is actively evolving.</p></div>
      <div className="code-window"><div className="code-toolbar"><span><i/><i/><i/></span><small>TERMINAL — CLONE NEXORA</small><button onClick={copyCommand} type="button">{copied?"COPIED":"COPY COMMAND"} ↗</button></div><pre><span className="code-muted"># Get the source</span>{"\n"}<span className="code-purple">git clone</span> <span className="code-string">{site.repository}</span>{"\n"}<span className="code-purple">cd</span> NEXORA{"\n"}<span className="code-muted"># Explore the project and its documentation</span></pre></div>
      <div className="source-note"><span>PUBLIC SOURCE REPOSITORY</span><a href={site.repository} target="_blank" rel="noreferrer">OPEN ON GITHUB ↗</a></div>
    </div></section>
    <section className="editorial-section faq-section"><div className="editorial-container faq-editorial"><div><div className="mono-eyebrow">04 · FAQ</div><h2>Good questions.<br/><em>Clear answers.</em></h2><p>Get the essentials before exploring the codebase.</p></div><div className="editorial-faq">{questions.map(([q,a])=><details key={q}><summary>{q}<i/></summary><p>{a}</p></details>)}</div></div></section>
    <section className="editorial-close"><div className="editorial-container"><div className="mono-eyebrow">THE NEXT CHAPTER IS OPEN</div><h2>Build what comes<br/><em>after today.</em></h2><div className="editorial-actions"><Link href="/developers" className="silver-button">Enter developer hub ↗</Link><Link href="/releases" className="quiet-link">Follow the roadmap ↗</Link></div></div></section>
  </>;
}
