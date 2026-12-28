import {Download} from '@/components/baixar';
import {Capture} from '@/components/captura';
import {Panel} from '@/components/painel';
import {Hero} from '@/components/topo';
import {Accordion, AccordionContent, AccordionItem, AccordionTrigger} from '@/components/ui/accordion';
import {Table, TableBody, TableCell, TableHead, TableHeader, TableRow} from '@/components/ui/table';
import {REPO, useRelease} from '@/versao';

const limits = [['Resolução', 'até 4K'], ['Quadros por segundo', '24 a 120'], ['Bitrate', '4 a 80 Mbps']];
const encoders = [
  ['NVIDIA', 'NVENC, em H.264 ou AV1', 'NVENC, em H.264 ou AV1'],
  ['AMD', 'AMF, em H.264 ou AV1', 'VA-API, em H.264 ou AV1'],
  ['Intel', 'Quick Sync, em H.264', 'VA-API, em H.264 ou AV1'],
  ['Sem GPU compatível', 'Processador, em H.264', 'Processador, em H.264 ou AV1'],
];
const models = [['Rápida', '75'], ['Equilibrada', '142'], ['Mais precisa', '466']];
const questions = [
  ['Meus vídeos são enviados para algum lugar?', 'Não. A gravação, a transcrição e as preferências ficam no seu computador. A internet é usada para baixar atualizações e o modelo de transcrição.'],
  ['O Windows avisou que não conhece o app. É normal?', 'Sim. O instalador ainda não tem assinatura digital, e o Windows avisa sobre programas assim. O código e os arquivos de cada versão ficam no GitHub.'],
  ['Preciso instalar mais alguma coisa?', 'No Windows, só o WebView2 da Microsoft, que já vem com o Windows 11. No Fedora, o dnf instala o que faltar.'],
  ['Funciona no Ubuntu?', 'Ainda não há pacote para Ubuntu ou Debian. O pacote de Linux é feito para o Fedora 45, com GNOME em Wayland como foco.'],
  ['Não vejo o ícone na bandeja do GNOME. E agora?', 'O GNOME só mostra esses ícones com a extensão AppIndicator. Sem ela, fechar o painel apenas o minimiza.'],
  ['Dá para gravar a webcam?', 'Ainda não.'],
];

export function App() {
  const release = useRelease();
  return (
    <>
      <Hero release={release} />
      <Capture />

      <section id="desempenho" className="faixa bg-muted py-20 md:py-26">
        <div className="miolo">
          <h2 className="titulo max-w-[18em]">A placa de vídeo grava, o processador fica livre</h2>
          <p className="mt-4 mb-10 max-w-[38em] text-lg text-muted-foreground">O app usa o encoder da sua GPU quando ela tem um. Sem GPU compatível, a gravação continua pelo processador.</p>
          <dl className="mb-12 flex flex-wrap gap-x-18 gap-y-7">
            {limits.map(([name, value]) => (
              <div key={name}><dt className="text-muted-foreground">{name}</dt><dd className="text-[clamp(2.5rem,5vw,4rem)] leading-[1.1] font-bold tracking-[-.035em]">{value}</dd></div>
            ))}
          </dl>
          <Table className="min-w-[600px] text-[17px]">
            <TableHeader><TableRow className="border-b-2 border-foreground hover:bg-transparent">{['Seu computador', 'Windows', 'Fedora'].map(head => <TableHead key={head} className="h-12 px-4 font-bold first:pl-0">{head}</TableHead>)}</TableRow></TableHeader>
            <TableBody>
              {encoders.map(([gpu, windows, fedora]) => (
                <TableRow key={gpu} className="border-[#c4c4ca] hover:bg-transparent">
                  <TableHead scope="row" className="h-auto py-4.5 pl-0 font-bold">{gpu}</TableHead><TableCell className="px-4 py-4.5">{windows}</TableCell><TableCell className="px-4 py-4.5">{fedora}</TableCell>
                </TableRow>
              ))}
            </TableBody>
          </Table>
          <p className="mt-5 text-[15px] text-muted-foreground">AV1 depende do modelo da placa e do driver. No Fedora, H.264 pela GPU AMD ou Intel precisa dos drivers do RPM Fusion.</p>
        </div>
      </section>

      <section id="transcricao" className="faixa bg-grafite py-20 text-white md:py-26">
        <div className="miolo flex flex-wrap items-center gap-x-20 gap-y-12 lg:flex-nowrap">
          <div className="min-w-0 flex-[1_1_420px] lg:order-last">
            <h2 className="titulo">O vídeo vira texto sem sair do computador</h2>
            <p className="mt-4 mb-8 max-w-[34em] text-lg text-[#cfcfd4]">Arraste um vídeo para a aba Transcrição. O Whisper roda no seu processador, reconhece o idioma e salva a legenda ao lado do arquivo.</p>
            <dl className="border-b border-[#4a4a4f]">
              {models.map(([name, size]) => <div key={name} className="flex justify-between gap-5 border-t border-[#4a4a4f] py-4"><dt className="font-semibold">{name}</dt><dd className="text-[#cfcfd4]">modelo de {size} MiB</dd></div>)}
            </dl>
            <p className="mt-4 text-[15px] text-[#cfcfd4]">O modelo é baixado uma vez, só quando você pedir.</p>
          </div>
          <div className="mx-auto w-full max-w-[460px] shrink-0"><Panel title="Demonstração da aba Transcrição" tab="transcription" lazy /></div>
        </div>
      </section>

      <section id="perguntas" className="faixa py-20 md:py-26">
        <div className="miolo grid gap-x-18 gap-y-8 lg:grid-cols-[minmax(0,1fr)_minmax(0,2fr)]">
          <h2 className="titulo">Antes de instalar</h2>
          <Accordion type="single" collapsible defaultValue="0" className="border-y">
            {questions.map(([question, answer], index) => (
              <AccordionItem key={question} value={String(index)}>
                <AccordionTrigger className="items-center py-5 text-[19px] leading-snug font-semibold">{question}</AccordionTrigger>
                <AccordionContent className="max-w-[40em] pb-6 text-[17px] text-muted-foreground">{answer}</AccordionContent>
              </AccordionItem>
            ))}
          </Accordion>
        </div>
      </section>

      <Download release={release} />

      <footer className="faixa bg-foreground py-9 text-[#cfcfd4]">
        <div className="miolo flex flex-wrap justify-between gap-x-7 gap-y-2">
          <span className="py-2">Fast Record, software livre sob a licença MIT</span>
          <span className="flex flex-wrap gap-x-6 text-white">
            <a href={REPO} className="py-2 underline-offset-4 hover:underline">Código no GitHub</a>
            <a href={`${REPO}/issues`} className="py-2 underline-offset-4 hover:underline">Relatar um problema</a>
          </span>
        </div>
      </footer>
    </>
  );
}
