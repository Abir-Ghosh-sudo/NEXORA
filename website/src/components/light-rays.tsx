"use client";

import { useEffect, useRef } from "react";
import { Mesh, Program, Renderer, Triangle } from "ogl";

type LightRaysProps = {
  raysColor?: string;
  raysSpeed?: number;
  lightSpread?: number;
  rayLength?: number;
  mouseInfluence?: number;
  noiseAmount?: number;
  distortion?: number;
  className?: string;
};

function toRgb(hex: string): [number, number, number] {
  const value = hex.replace("#", "");
  const normalized = value.length === 3 ? value.split("").map((part) => part + part).join("") : value;
  if (!/^[\da-f]{6}$/i.test(normalized)) return [1, 1, 1];
  return [0, 2, 4].map((offset) => parseInt(normalized.slice(offset, offset + 2), 16) / 255) as [number, number, number];
}

/**
 * Lightweight OGL light rays for the homepage hero.
 * The canvas is decorative, pauses off-screen, and respects reduced motion.
 */
export function LightRays({
  raysColor = "#e8eaf2",
  raysSpeed = 0.42,
  lightSpread = 0.82,
  rayLength = 1.65,
  mouseInfluence = 0.12,
  noiseAmount = 0.025,
  distortion = 0.035,
  className = "",
}: LightRaysProps) {
  const hostRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    const host = hostRef.current;
    if (!host) return;

    const reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
    if (reducedMotion) return;

    let renderer: Renderer | null = null;
    let animationFrame = 0;
    let visible = false;
    let disposed = false;
    let resizeObserver: ResizeObserver | null = null;
    let intersectionObserver: IntersectionObserver | null = null;
    let mesh: Mesh | null = null;
    let buffer: ReturnType<Renderer["gl"]["createBuffer"]> = null;
    const pointer = { x: 0.5, y: 0.45 };
    const smoothPointer = { x: 0.5, y: 0.45 };

    const vertex = `
      attribute vec2 position;
      varying vec2 vUv;
      void main() {
        vUv = position * 0.5 + 0.5;
        gl_Position = vec4(position, 0.0, 1.0);
      }
    `;

    const fragment = `
      precision highp float;
      uniform float iTime;
      uniform vec2 iResolution;
      uniform vec2 rayPos;
      uniform vec2 rayDir;
      uniform vec3 raysColor;
      uniform float raysSpeed;
      uniform float lightSpread;
      uniform float rayLength;
      uniform vec2 mousePos;
      uniform float mouseInfluence;
      uniform float noiseAmount;
      uniform float distortion;
      varying vec2 vUv;

      float hash(vec2 p) {
        return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
      }

      float rayStrength(vec2 origin, vec2 direction, vec2 point, float seed, float speed) {
        vec2 delta = point - origin;
        float distanceToPoint = length(delta);
        vec2 directionToPoint = normalize(delta + vec2(0.0001));
        float angle = max(dot(directionToPoint, direction), 0.0);
        float wave = distortion * sin(iTime * 1.25 + distanceToPoint * 0.006 + seed);
        float spread = pow(max(angle + wave, 0.0), 1.0 / max(lightSpread, 0.001));
        float lengthFade = 1.0 - smoothstep(iResolution.x * 0.08, max(iResolution.x, iResolution.y) * rayLength, distanceToPoint);
        float flicker = 0.72 + 0.18 * sin(iTime * speed + seed + angle * 31.0);
        float rays = 0.5 + 0.5 * sin(angle * 38.0 + iTime * speed + seed);
        return spread * lengthFade * flicker * (0.22 + rays * 0.22);
      }

      void main() {
        vec2 point = gl_FragCoord.xy;
        vec2 direction = normalize(rayDir);
        vec2 mousePoint = mousePos * iResolution;
        vec2 mouseDirection = normalize(mousePoint - rayPos + vec2(0.0001));
        direction = normalize(mix(direction, mouseDirection, mouseInfluence));

        float r1 = rayStrength(rayPos, direction, point, 1.2, raysSpeed);
        float r2 = rayStrength(rayPos, direction, point, 3.7, raysSpeed * 0.73);
        float r3 = rayStrength(rayPos, direction, point, 5.1, raysSpeed * 1.21);
        float intensity = (r1 + r2 + r3) * 0.62;
        float grain = (hash(point * 0.08 + iTime * 0.03) - 0.5) * noiseAmount;
        vec3 color = raysColor * max(intensity + grain, 0.0);
        float vignette = smoothstep(0.0, 0.22, vUv.x) * smoothstep(0.0, 0.22, 1.0 - vUv.x);
        float alpha = clamp(intensity * vignette * 0.72, 0.0, 0.32);
        gl_FragColor = vec4(color * vignette, alpha);
      }
    `;

    const onPointerMove = (event: PointerEvent) => {
      const bounds = host.getBoundingClientRect();
      pointer.x = Math.min(1, Math.max(0, (event.clientX - bounds.left) / bounds.width));
      pointer.y = Math.min(1, Math.max(0, (event.clientY - bounds.top) / bounds.height));
    };

    const stop = () => {
      if (animationFrame) cancelAnimationFrame(animationFrame);
      animationFrame = 0;
    };

    const start = () => {
      if (!renderer || !mesh || animationFrame || !visible || disposed) return;
      const gl = renderer.gl;
      const uniforms = mesh.program.uniforms;
      const draw = (time: number) => {
        if (!visible || disposed || !renderer || !mesh) {
          animationFrame = 0;
          return;
        }
        uniforms.iTime.value = time * 0.001;
        smoothPointer.x += (pointer.x - smoothPointer.x) * 0.035;
        smoothPointer.y += (pointer.y - smoothPointer.y) * 0.035;
        uniforms.mousePos.value = [smoothPointer.x, 1 - smoothPointer.y];
        renderer.render({ scene: mesh });
        animationFrame = requestAnimationFrame(draw);
      };
      animationFrame = requestAnimationFrame(draw);
      void gl;
    };

    try {
      renderer = new Renderer({ dpr: Math.min(window.devicePixelRatio || 1, 1.5), alpha: true, antialias: false });
      const gl = renderer.gl;
      gl.canvas.className = "light-rays-canvas";
      gl.canvas.setAttribute("aria-hidden", "true");
      host.appendChild(gl.canvas);

      const uniforms = {
        iTime: { value: 0 },
        iResolution: { value: [1, 1] },
        rayPos: { value: [0, 0] },
        rayDir: { value: [0, 1] },
        raysColor: { value: toRgb(raysColor) },
        raysSpeed: { value: raysSpeed },
        lightSpread: { value: lightSpread },
        rayLength: { value: rayLength },
        mousePos: { value: [0.5, 0.55] },
        mouseInfluence: { value: mouseInfluence },
        noiseAmount: { value: noiseAmount },
        distortion: { value: distortion },
      };
      const program = new Program(gl, { vertex, fragment, uniforms, transparent: true, depthTest: false, depthWrite: false });
      mesh = new Mesh(gl, { geometry: new Triangle(gl), program });
      buffer = null;

      const resize = () => {
        if (!renderer || !host) return;
        const width = Math.max(1, host.clientWidth);
        const height = Math.max(1, host.clientHeight);
        renderer.setSize(width, height);
        const dpr = renderer.dpr;
        uniforms.iResolution.value = [width * dpr, height * dpr];
        uniforms.rayPos.value = [width * dpr * 0.5, -height * dpr * 0.12];
        uniforms.rayDir.value = [0, 1];
      };

      resizeObserver = new ResizeObserver(resize);
      resizeObserver.observe(host);
      resize();
      intersectionObserver = new IntersectionObserver(([entry]) => {
        visible = entry.isIntersecting;
        if (visible) start();
        else stop();
      }, { threshold: 0.05 });
      intersectionObserver.observe(host);
      window.addEventListener("pointermove", onPointerMove, { passive: true });
    } catch {
      host.classList.add("light-rays-unavailable");
    }

    return () => {
      disposed = true;
      stop();
      resizeObserver?.disconnect();
      intersectionObserver?.disconnect();
      window.removeEventListener("pointermove", onPointerMove);
      if (renderer) {
        if (renderer.gl.canvas.parentNode === host) host.removeChild(renderer.gl.canvas);
        renderer.gl.getExtension("WEBGL_lose_context")?.loseContext();
      }
      if (buffer && renderer) renderer.gl.deleteBuffer(buffer);
      mesh = null;
      renderer = null;
    };
  }, [distortion, lightSpread, mouseInfluence, noiseAmount, rayLength, raysColor, raysSpeed]);

  return <div ref={hostRef} className={`light-rays-layer ${className}`} aria-hidden="true" />;
}

export default LightRays;
