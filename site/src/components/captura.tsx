import {useState} from 'react';
import {Tabs, TabsContent, TabsList, TabsTrigger} from '@/components/ui/tabs';

const areas = [
  {id: 'tela', name: 'Tela inteira', text: 'Com mais de um monitor, você escolhe qual gravar.', box: {left: '0%', top: '0%', width: '100%', height: '100%'}},
  {id: 'janela', name: 'Janela', text: 'Grava um programa só. Dá para trocar de janela sem parar.', box: {left: '7%', top: '10%', width: '54%', height: '62%'}},
  {id: 'regiao', name: 'Região', text: 'Marque com o mouse a parte da tela que interessa.', box: {left: '9%', top: '22%', width: '38%', height: '46%'}},
];

function Desktop({box}: {box: React.CSSProperties}) {
  const line = 'h-[3.4%] rounded-sm';
  return (
    <div className="aspect-[16/10] rounded-[18px] bg-[#26262a] p-3" aria-hidden="true">
      <div className="relative size-full overflow-hidden rounded-md bg-[#2f6fb8]">
        <div className="absolute right-[30%] -bottom-[32%] -left-[10%] h-[80%] rounded-[50%] bg-[#245a99]" />
        <div className="absolute -right-[20%] -bottom-[40%] left-[34%] h-[80%] rounded-[50%] bg-[#1b4679]" />
        <div className="absolute top-[10%] left-[7%] h-[62%] w-[54%] overflow-hidden rounded-lg bg-white">
          <div className="h-[12%] bg-[#e2e4e8]" />
          <div className="flex h-[88%] flex-col gap-[5%] p-[6%]">
            <div className="h-[9%] w-[58%] rounded-sm bg-foreground" />
            <div className={`${line} w-[90%] bg-[#cfd2d8]`} /><div className={`${line} w-[78%] bg-[#cfd2d8]`} />
            <div className="mt-[2%] h-[42%] w-[46%] rounded bg-[#f3b83f]" />
          </div>
        </div>
        <div className="absolute top-[32%] left-[52%] h-[48%] w-[40%] overflow-hidden rounded-lg bg-[#1d1f24]">
          <div className="h-[14%] bg-[#34373e]" />
          <div className="flex h-[86%] flex-col gap-[7%] p-[7%]">
            {[['62%', '#7cc4ff'], ['80%', '#5f646e'], ['44%', '#ff9ba1'], ['70%', '#5f646e'], ['54%', '#5f646e']].map(([width, background], i) => <div key={i} className={line} style={{width, background}} />)}
          </div>
        </div>
        <div className="absolute inset-x-0 bottom-0 h-[8%] bg-[#11131a]" />
        <div className="absolute rounded-lg shadow-[0_0_0_2000px_rgba(10,10,14,.62)] outline-4 -outline-offset-4 outline-[#ff3b47] transition-all duration-300" style={box} />
      </div>
    </div>
  );
}

export function Capture() {
  const [area, setArea] = useState('regiao');
  const selected = areas.find(item => item.id === area)!;
  return (
    <section id="captura" className="faixa py-20 md:py-26">
      <Tabs value={area} onValueChange={setArea} orientation="vertical" className="miolo grid items-center gap-x-18 gap-y-10 lg:grid-cols-[minmax(0,5fr)_minmax(0,7fr)]">
        <div>
          <h2 className="titulo">Só entra no vídeo o que você escolher</h2>
          <p className="mt-4 mb-7 text-lg text-muted-foreground">Escolha a área antes de gravar. O microfone e o áudio do PC são ligados separadamente e saem juntos no MP4.</p>
          <TabsList aria-label="Área gravada" className="w-full items-stretch rounded-none bg-transparent p-0">
            {areas.map(item => (
              <TabsTrigger key={item.id} value={item.id} className="h-auto flex-col items-start gap-0.5 rounded-none border-0 border-t border-border px-4 py-4.5 text-left text-[17px] font-normal whitespace-normal text-muted-foreground shadow-none! hover:bg-muted data-[state=active]:bg-muted data-[state=active]:text-muted-foreground">
                <span className="text-xl font-bold text-foreground">{item.name}</span>{item.text}
              </TabsTrigger>
            ))}
          </TabsList>
        </div>
        <TabsContent value={area}>
          <span className="sr-only">Exemplo: {selected.name}. {selected.text}</span>
          <Desktop box={selected.box} />
        </TabsContent>
      </Tabs>
    </section>
  );
}
