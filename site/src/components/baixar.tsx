import {CheckIcon, CopyIcon} from 'lucide-react';
import {useState} from 'react';
import {Button} from '@/components/ui/button';
import type {Release} from '@/versao';

const card = 'flex min-w-0 flex-col items-start gap-3.5 rounded-[18px] bg-white p-6 sm:p-8';

export function Download({release}: {release: Release}) {
  const [copied, setCopied] = useState(false);
  const command = `sudo dnf install ./${release.rpmName}`;
  const copy = () => navigator.clipboard.writeText(command).then(() => {
    setCopied(true);
    setTimeout(() => setCopied(false), 2000);
  }).catch(() => {});

  return (
    <section id="baixar" className="faixa bg-gravar py-20 md:py-24">
      <div className="miolo">
        <h2 className="mb-10 text-[clamp(2.5rem,5vw,4rem)] leading-none font-bold tracking-[-.035em] text-white">Baixe o Fast Record</h2>
        <div className="grid gap-6 md:grid-cols-2">
          <div className={card}>
            <h3 className="text-[26px] font-bold tracking-tight">Windows</h3>
            <p className="text-muted-foreground">Não pede senha de administrador e se atualiza pelo próprio app.</p>
            <Button asChild size="lg" className="mt-auto h-13 px-6 text-[17px] font-semibold"><a href={release.setup}>Baixar instalador</a></Button>
            <a href={release.zip} className="py-2 underline underline-offset-4 hover:no-underline">Versão portátil em ZIP</a>
          </div>
          <div className={card}>
            <h3 className="text-[26px] font-bold tracking-tight">Fedora 45</h3>
            <p className="text-muted-foreground">Baixe o pacote e instale pelo terminal, na pasta do arquivo.</p>
            <div className="flex w-full items-center gap-2 rounded-lg bg-muted py-2 pr-2 pl-4">
              <code className="min-w-0 flex-1 text-[15px] [overflow-wrap:anywhere]">{command}</code>
              <Button variant="ghost" onClick={copy} aria-label={copied ? 'Comando copiado' : 'Copiar comando'} className="size-11 hover:bg-white">{copied ? <CheckIcon className="size-5" /> : <CopyIcon className="size-5" />}</Button>
            </div>
            <Button asChild size="lg" className="mt-auto h-13 px-6 text-[17px] font-semibold"><a href={release.rpm}>Baixar pacote RPM</a></Button>
          </div>
        </div>
      </div>
    </section>
  );
}
