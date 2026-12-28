import {useEffect, useRef, useState} from 'react';
import {Panel, type PanelState} from '@/components/painel';
import {Button} from '@/components/ui/button';
import {REPO, type Release} from '@/versao';

const links = [['#captura', 'Captura'], ['#desempenho', 'Desempenho'], ['#transcricao', 'Transcrição'], ['#perguntas', 'Perguntas'], [REPO, 'GitHub']];
const corners = ['-left-2 -top-2', '-right-2 -top-2', '-left-2 -bottom-2', '-right-2 -bottom-2'];
const clock = (total: number) => [total / 3600, (total % 3600) / 60, total % 60].map(x => String(Math.floor(x)).padStart(2, '0')).join(':');

export function Mark() {
  return (
    <svg width="26" height="26" viewBox="0 0 22 22" fill="none" aria-hidden="true">
      <circle cx="11" cy="11" r="7.5" stroke="#fff" strokeWidth="7" />
      <path d="M3.64 9.57A7.5 7.5 0 0 1 11.5 3.52" stroke="#7d1520" strokeWidth="7" />
    </svg>
  );
}

/** A primeira tela é uma região marcada, como no app: a etiqueta mostra o tamanho real dela. */
export function Hero({release}: {release: Release}) {
  const area = useRef<HTMLDivElement>(null);
  const [size, setSize] = useState('');
  const [panel, setPanel] = useState<PanelState>({recording: false, paused: false, seconds: 0});
  const [linux, setLinux] = useState(false);

  useEffect(() => {
    setLinux(/Linux/.test(navigator.userAgent) && !/Android/.test(navigator.userAgent));
    const node = area.current!;
    const observer = new ResizeObserver(() => setSize(`${node.offsetWidth} × ${node.offsetHeight}`));
    observer.observe(node);
    return () => observer.disconnect();
  }, []);

  const downloads = [
    <Button key="windows" asChild size="lg" variant={linux ? 'outline' : 'default'} className="h-14 px-6 text-lg font-semibold"><a href={release.setup}>Baixar para Windows</a></Button>,
    <Button key="fedora" asChild size="lg" variant={linux ? 'default' : 'outline'} className="h-14 px-6 text-lg font-semibold"><a href={release.rpm}>Baixar para Fedora</a></Button>,
  ];

  return (
    <div className="faixa bg-gravar pb-24">
      <header className="miolo flex min-h-20 flex-wrap items-center gap-x-7 py-3 text-white">
        <a href="#topo" className="flex min-h-11 items-center gap-2.5 text-xl font-bold"><Mark />Fast Record</a>
        <nav aria-label="Principal" className="flex flex-wrap gap-x-6 text-base font-medium md:ml-auto">
          {links.map(([href, text]) => <a key={href} href={href} className="py-2.5 underline-offset-4 hover:underline">{text}</a>)}
        </nav>
      </header>

      <main id="topo" ref={area} className="miolo relative mt-5 flex flex-wrap items-center gap-x-12 gap-y-10 bg-white px-5 py-10 shadow-[0_0_0_2px_#fff,0_0_0_4px_#161618] sm:p-12 lg:flex-nowrap lg:p-14">
        {corners.map(corner => <span key={corner} aria-hidden="true" className={`absolute size-4 border-3 border-foreground bg-white ${corner}`} />)}
        <p aria-hidden="true" className="absolute -bottom-12 left-5 flex h-8 items-center gap-2 rounded-lg bg-foreground px-3 text-sm font-semibold text-white tabular-nums">
          {panel.recording
            ? <><span className={`size-2.5 rounded-full bg-[#ff3b47] ${panel.paused ? '' : 'animate-pulse'}`} />{panel.paused ? 'Pausado' : 'Gravando'} {clock(panel.seconds)}</>
            : size || 'Região'}
        </p>
        <div className="flex min-w-0 flex-[1_1_440px] flex-col items-start gap-6">
          <h1 className="text-[clamp(2.6rem,5.4vw,4.375rem)] leading-none font-bold tracking-[-.035em]">Grave a tela e volte ao que estava fazendo.</h1>
          <p className="max-w-[30em] text-xl leading-[1.45] text-muted-foreground">O Fast Record fica na bandeja do sistema, abre um painel pequeno e começa a gravar em um clique. Gratuito e de código aberto.</p>
          <div className="flex flex-wrap gap-3">{linux ? downloads.reverse() : downloads}</div>
          <p className="text-[15px] text-muted-foreground">{release.version && <>Versão {release.version}. </>}Para Windows 10 (1903 ou mais novo), Windows 11 e Fedora 45, 64 bits.</p>
        </div>
        <div className="mx-auto w-full max-w-[460px] shrink-0">
          <Panel title="Demonstração do painel do Fast Record" onState={setPanel} />
          <p className="mt-3.5 text-center text-[15px] text-muted-foreground">Este é o painel do app. Pode clicar: aqui nada é gravado.</p>
        </div>
      </main>
    </div>
  );
}
