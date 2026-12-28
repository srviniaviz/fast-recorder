import {useEffect, useRef, useState} from 'react';

const WIDTH = 460;
const HEIGHT = 570;

export type PanelState = {recording: boolean; paused: boolean; seconds: number};

type Props = {title: string; tab?: string; lazy?: boolean; onState?: (state: PanelState) => void};

/** A interface real do app, rodando com um programa simulado (scripts/painel-simulado.js). */
export function Panel({title, tab, lazy, onState}: Props) {
  const box = useRef<HTMLDivElement>(null);
  const frame = useRef<HTMLIFrameElement>(null);
  const [scale, setScale] = useState(1);

  useEffect(() => {
    const observer = new ResizeObserver(([entry]) => setScale(Math.min(1, entry.contentRect.width / WIDTH)));
    observer.observe(box.current!);
    return () => observer.disconnect();
  }, []);

  useEffect(() => {
    if (!onState) return;
    const receive = (event: MessageEvent) => {
      if (event.source === frame.current?.contentWindow && event.data?.source === 'fast-record-painel') onState(event.data);
    };
    window.addEventListener('message', receive);
    return () => window.removeEventListener('message', receive);
  }, [onState]);

  return (
    <div ref={box} className="w-full overflow-hidden rounded-[18px] bg-[#242426] shadow-[0_24px_50px_rgba(22,22,24,.35)]" style={{maxWidth: WIDTH, height: HEIGHT * scale}}>
      <iframe
        ref={frame}
        title={title}
        src={`${import.meta.env.BASE_URL}painel.html${tab ? `?aba=${tab}` : ''}`}
        loading={lazy ? 'lazy' : 'eager'}
        width={WIDTH}
        height={HEIGHT}
        className="block max-w-none origin-top-left border-0"
        style={{transform: scale < 1 ? `scale(${scale})` : undefined}}
      />
    </div>
  );
}
