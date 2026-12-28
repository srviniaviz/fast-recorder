// Grava o conteúdo da página no HTML final, para ela abrir sem esperar o JavaScript.
import {readFileSync, writeFileSync} from 'node:fs';
import {render} from '../node_modules/.ssr/entrada-servidor.js';

const file = new URL('../dist/index.html', import.meta.url);
const html = readFileSync(file, 'utf8');
if (!html.includes('<!--app-->')) throw new Error('dist/index.html não tem o lugar do conteúdo');
writeFileSync(file, html.replace('<!--app-->', () => render()));
