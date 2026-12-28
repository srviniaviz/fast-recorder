// Gera public/painel.html com a interface real do app (src/ui/AppPage.h),
// para que a demonstração do site acompanhe o programa.
import {mkdirSync, readFileSync, writeFileSync} from 'node:fs';

const root = new URL('../', import.meta.url);
const header = readFileSync(new URL('../src/ui/AppPage.h', root), 'utf8');
const mock = readFileSync(new URL('scripts/painel-simulado.js', root), 'utf8');
const page = [...header.matchAll(/LR"HTML\(([\s\S]*?)\)HTML"/g)].map(match => match[1]).join('');
if (!page.includes('window.fastRecord=') || !page.includes('</head>')) {
  throw new Error('Não encontrei a página do painel em src/ui/AppPage.h');
}

const head = '<meta name="robots" content="noindex"><meta name="viewport" content="width=device-width">'
  + '<style>html,body{background:transparent;color-scheme:normal}.fr{color-scheme:dark}.marca b+.peq{display:none}</style>'
  + `<script>${mock}</script></head>`;
mkdirSync(new URL('public/', root), {recursive: true});
writeFileSync(new URL('public/painel.html', root), page.replace('</head>', () => head));
