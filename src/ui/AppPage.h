#pragma once

namespace fastrecord::ui {

// The page is split into several adjacent literals because older MSVC
// toolsets reject a single string literal larger than ~16 KB (C2026).
inline constexpr wchar_t kAppPage[] =
LR"HTML(<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<title>Fast Record</title>
<style>
/* ---------- Variáveis: mude cores, tamanhos e espaços aqui ---------- */
.fr{
  --fundo:#242426; --barra:#363639; --superficie:#2f2f32; --hover:#3a3a3e; --elevada:#434347; --botao:#505055; --linha:#3f3f43; --borda:#8e8e94;
  --texto:#ffffff; --texto-2:#b6b6bc; --desativado:#a6a6ac;
  --rec:#ff3b47; --rec-botao:#d92b38; --rec-hover:#df3340; --rec-press:#b01f2b; --rec-texto:#ff9ba1;
  --apoio:#0b6bdc; --apoio-hover:#1570de; --apoio-press:#0957b5; --apoio-texto:#8cc0ff;
  --sucesso:#86dba6; --aviso:#f5d36b; --erro:#ffb878;
  --t-12:12px; --t-13:13px; --t-14:14px; --t-15:15px; --t-tempo:40px;
  --raio-janela:18px; --raio-g:13px; --raio-m:9px; --raio-doca:22px; --margem:12px;
  --fonte:'Segoe UI Variable Text','Segoe UI',system-ui,sans-serif;
  --fonte-titulo:'Segoe UI Variable Display','Segoe UI',system-ui,sans-serif;
}
/* ---------- Base ---------- */
.fr,.fr *{box-sizing:border-box}
.fr{position:relative;width:100%;height:100%;border-radius:var(--raio-janela);overflow:hidden;display:flex;flex-direction:column;background:var(--fundo);color:var(--texto);font:400 var(--t-14)/20px var(--fonte);user-select:none}
.fr::after{content:"";position:absolute;inset:0;border-radius:inherit;box-shadow:inset 0 0 0 1px rgba(255,255,255,.13);pointer-events:none;z-index:9}
.fr button,.fr input{font:inherit;color:inherit;letter-spacing:inherit}
.fr button{border:0;background:none;padding:0;cursor:pointer}
.fr button:disabled{cursor:default}
.fr svg{display:block;flex:none}
.fr p,.fr h2,.fr h3,.fr ul{margin:0;padding:0;list-style:none}
.fr :focus{outline:none}
.fr :focus-visible{outline:2px solid var(--apoio-texto);outline-offset:2px}
.fr .so-leitor{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%);white-space:nowrap}
.fr .corta{overflow:hidden;text-overflow:ellipsis;white-space:nowrap;min-width:0}
.fr .peq{font-size:var(--t-12);line-height:16px;color:var(--texto-2)}
.fr .forte{font-weight:600}
.fr .num{font-variant-numeric:tabular-nums}
/* ---------- Botões ---------- */
.fr .btn{height:32px;padding:0 13px;border-radius:8px;font-size:var(--t-13);font-weight:600;display:inline-flex;align-items:center;justify-content:center;gap:7px;white-space:nowrap;flex:none}
.fr .btn.pri{background:var(--apoio);box-shadow:inset 0 1px 0 rgba(255,255,255,.18)}
.fr .btn.pri:hover{background:var(--apoio-hover);box-shadow:0 0 0 3px rgba(74,152,255,.3)}
.fr .btn.pri:active{background:var(--apoio-press);box-shadow:none}
.fr .btn.rec{background:var(--rec-botao);box-shadow:inset 0 1px 0 rgba(255,255,255,.2)}
.fr .btn.rec:hover{background:var(--rec-hover);box-shadow:0 0 0 3px rgba(255,59,71,.3)}
.fr .btn.rec:active{background:var(--rec-press);box-shadow:none}
.fr .btn.sec{background:var(--botao);box-shadow:inset 0 1px 0 rgba(255,255,255,.1)}
.fr .btn.sec:hover{background:#5f5f65}
.fr .btn.sec:active{background:#434347;box-shadow:none}
.fr .btn.txt{height:28px;padding:0 8px;font-weight:400;color:var(--apoio-texto)}
.fr .btn.txt:hover{background:var(--hover);color:#b5d6ff}
.fr .btn.txt:active{background:var(--superficie)}
.fr .btn:disabled{background:#38383b;color:var(--desativado);box-shadow:none}
.fr .btn.txt:disabled{background:none}
.fr .btn.larga{width:100%;height:40px;font-size:var(--t-14);border-radius:10px}
.fr .btn .bola{width:14px;height:14px;border-radius:50%;background:#fff}
.fr .ico{width:30px;height:30px;border-radius:8px;display:grid;place-items:center;color:var(--texto-2);flex:none}
.fr .ico:hover{background:rgba(255,255,255,.13);color:#fff}
.fr .ico:active{background:rgba(255,255,255,.06)}
.fr .ico:disabled{color:#77777d;background:none}
/* ---------- Barra superior: botões da janela e abas ---------- */
.fr .barra{height:52px;flex:none;background:var(--barra);border-bottom:1px solid #161617;display:flex;align-items:center;gap:12px;padding:0 12px;}
.fr .botoes{display:flex;gap:8px}
.fr .bola-j{width:26px;height:26px;border-radius:50%;background:var(--botao);color:#e6e6ea;display:grid;place-items:center}
.fr .bola-j:hover{background:#6a6a70;color:#fff}.fr .bola-j:active{background:#434347}
.fr .bola-j[aria-pressed=true]{background:var(--apoio);color:#fff}
.fr .abas{padding:2px;border-radius:9px;background:#28282a;display:flex}
.fr .aba{position:relative;height:28px;padding:0 10px;border-radius:7px;font-size:var(--t-13);color:#e2e2e6}
.fr .aba:hover{color:#fff;background:#3a3a3e}
.fr .aba:active{background:#323235}
.fr .aba[aria-selected=true]{background:#68686d;color:#fff;font-weight:600;box-shadow:0 1px 2px rgba(0,0,0,.35)}
.fr .aba:focus-visible{outline-offset:-2px}
.fr .aba:disabled{color:var(--desativado);background:none}
.fr .novidade{position:absolute;right:-1px;top:-2px;width:10px;height:10px;border-radius:50%;background:#58a6ff;border:2px solid #28282a;box-sizing:content-box}
/* ---------- Linha da marca ---------- */
.fr .marca{height:42px;flex:none;display:flex;align-items:center;gap:7px;padding:6px 14px 0 18px}
.fr .marca b{font:600 var(--t-13)/20px var(--fonte-titulo)}
.fr .marca .dir{margin-left:auto}
.fr .privado{display:flex;align-items:center;gap:6px;padding-right:4px}
/* ---------- Doca: fontes e gravação (altura fixa em todos os estados) ---------- */
.fr .doca{position:relative;z-index:2;height:78px;flex:none;margin:10px var(--margem) var(--margem);padding:0 13px;border-radius:var(--raio-doca);background:var(--elevada);box-shadow:0 8px 26px rgba(0,0,0,.45),inset 0 0 0 1px #66666b;display:flex;align-items:center;gap:10px}
.fr .grupo{display:flex;gap:2px}
.fr .fio{width:1px;height:34px;background:#626268;flex:none}
.fr .opt{position:relative;width:42px;height:42px;border-radius:10px;display:grid;place-items:center;color:#e6e6ea}
.fr .opt:hover{background:#525257}.fr .opt:active{background:#3a3a3e}
.fr .opt[role=radio][aria-checked=true]{background:#6c6c72;color:#fff;box-shadow:inset 0 0 0 1.5px #a9a9af}
.fr .opt[role=switch][aria-checked=true]{background:var(--apoio);color:#fff}
.fr .opt[role=switch][aria-checked=true]:hover{background:var(--apoio-hover)}
.fr .dica{position:absolute;bottom:calc(100% + 20px);left:50%;transform:translateX(-50%);width:max-content;padding:8px 12px;border-radius:10px;background:#58585d;box-shadow:0 6px 20px rgba(0,0,0,.5),inset 0 0 0 1px #77777d;text-align:left;font-size:var(--t-13);line-height:18px;color:#fff;visibility:hidden;opacity:0;pointer-events:none}
.fr .dica .peq{display:block;color:#e2e2e6}
.fr [role=radio] .dica{left:-6px;transform:none}
.fr [role=radio]+[role=radio] .dica{left:-50px}
.fr [role=radio]+[role=radio]+[role=radio] .dica{left:-94px}
.fr .opt:hover .dica{visibility:visible;opacity:1;transition:opacity .12s .4s}
.fr .opt:focus-visible .dica{visibility:visible;opacity:1}
.fr .gravar{flex:1;height:48px;padding:0 10px;border-radius:14px;font:600 var(--t-15)/20px var(--fonte-titulo);gap:9px}
.fr .esq{flex:1;min-width:0;padding-left:5px}
.fr .estado{display:flex;align-items:center;gap:7px;height:18px;font-size:var(--t-12);line-height:16px;font-weight:600;color:var(--rec-texto)}
.fr .ponto{width:8px;height:8px;border-radius:50%;background:var(--rec);flex:none;animation:fr-pulso 1.6s ease-in-out infinite}
@keyframes fr-pulso{50%{opacity:.35}}
@media (prefers-reduced-motion:reduce){.fr *{animation:none!important;transition:none!important}}
.fr .tempo{font:600 var(--t-tempo)/44px var(--fonte-titulo);letter-spacing:-1px;font-variant-numeric:tabular-nums}
.fr .linha-tempo{display:flex;align-items:center;gap:8px}
.fr.pausado .estado{color:#fff}
.fr.pausado .estado .pausa{display:flex;align-items:center;gap:3px;height:18px;padding:0 8px 0 4px;border-radius:9px;background:#fff;color:#1c1c1e;flex:none}
.fr.pausado .tempo{color:#c4c4ca}
.fr .travados{display:grid;gap:4px;font-size:var(--t-12);line-height:16px;color:#dcdce1;flex:none}
.fr .travados span{display:flex;align-items:center;gap:5px}
.fr .redondo{width:48px;height:48px;border-radius:50%;background:#626268;display:grid;place-items:center;flex:none}
.fr .redondo:hover{background:#74747a}.fr .redondo:active{background:#505055}
.fr .redondo.claro{background:#fff;color:#1c1c1e}.fr .redondo.claro:hover{box-shadow:0 0 0 3px rgba(255,255,255,.25)}.fr .redondo.claro:active{background:#d2d2d7}
.fr .redondo.vermelho{background:var(--rec-botao)}.fr .redondo.vermelho:hover{background:var(--rec-hover);box-shadow:0 0 0 3px rgba(255,59,71,.3)}
.fr .redondo.vermelho::before{content:"";width:18px;height:18px;border-radius:50%;background:#fff}
.fr .trocar{height:28px;padding:0 10px}
.fr .estado .corta{color:#fff;font-weight:400}
.fr .falha{flex:1;display:flex;align-items:center;gap:10px;padding-left:6px;color:var(--erro);font-weight:600;font-size:var(--t-13);line-height:18px}
.fr .msg-erro{display:flex;align-items:center;gap:8px;color:var(--erro);font-weight:600}
/* ---------- Ícone de programa ---------- */
.fr .prog{width:28px;height:28px;border-radius:7px;display:grid;place-items:center;flex:none;color:#101114;font-weight:600}
.fr .prog.mini{width:18px;height:18px;border-radius:5px;font-size:var(--t-12)}
.fr .prog.inicial{background:#606066;color:#fff}
/* ---------- Conteúdo ---------- */
.fr .conteudo{flex:1;min-height:0;display:flex;flex-direction:column;padding:6px var(--margem) 0}
.fr .rola{min-height:0;overflow-y:auto;scrollbar-width:thin;scrollbar-color:#77777d transparent}
.fr .caixa{border-radius:var(--raio-g);background:var(--superficie);box-shadow:inset 0 0 0 1px var(--linha)}
.fr .vazio{flex:1;display:flex;flex-direction:column;align-items:center;justify-content:center;text-align:center;gap:6px;padding:0 40px}
.fr .vazio .btn{margin-top:12px}
.fr .vazio .simb{color:var(--texto-2);margin-bottom:4px}
/* Arquivos */
.fr .lista{padding:4px}
.fr .arq{height:51px;display:flex;align-items:center;gap:6px;padding:0 6px;border-radius:var(--raio-m);position:relative}
.fr .arq+.arq::before{content:"";position:absolute;left:42px;right:6px;top:0;height:1px;background:var(--linha)}
.fr .arq:hover{background:var(--hover)}
.fr .arq .tocar{color:#7ab7ff}
.fr .arq[aria-selected=true]{background:var(--apoio)}
.fr .arq[aria-selected=true]::before,.fr .arq[aria-selected=true]+.arq::before{display:none}
.fr .arq[aria-selected=true] .peq,.fr .arq[aria-selected=true] .ico{color:#fff}
.fr .arq:focus-visible{outline-offset:-2px}
.fr .arq[aria-selected=true]:focus-visible{outline-color:#fff}
.fr .arq .meio{flex:1;min-width:0;line-height:18px}.fr .arq .fim{text-align:right;white-space:nowrap;line-height:18px}
/* Transcrição */
.fr .trans{flex:1;min-height:0;display:flex;flex-direction:column;gap:12px}
.fr .soltar{flex:1;min-height:0;border-radius:var(--raio-g);border:1.5px dashed var(--borda);background:#29292c;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:12px;text-align:center;font-size:var(--t-15)}
.fr .soltar.sobre{border:2px solid #58a6ff;background:#22364f}
.fr .soltar .simb{color:var(--texto-2)}
)HTML"
LR"HTML(.fr .video{height:46px;flex:none;display:flex;align-items:center;gap:10px;padding:0 8px 0 14px}
.fr .video .corta{flex:1}
.fr .modelos-t{font-size:var(--t-13);font-weight:600;margin:0 6px -6px;flex:none}
.fr .modelos{flex:none;padding:3px;border-radius:12px;background:#1c1c1e;display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:3px}
.fr .modelo{height:48px;border-radius:var(--raio-m);font-size:var(--t-13);line-height:18px;display:flex;flex-direction:column;align-items:center;justify-content:center}
.fr .modelo:not(:disabled):hover{background:#323235}
.fr .modelo[aria-checked=true]{background:#5b5b60;font-weight:600;box-shadow:0 1px 3px rgba(0,0,0,.4),inset 0 0 0 1.5px #a9a9af}
.fr .modelo[aria-checked=true] .peq{color:#ececf0}
.fr .modelo:disabled:not([aria-checked=true]),.fr .modelo:disabled:not([aria-checked=true]) .peq{color:var(--desativado)}
.fr .andamento{flex:1;display:flex;flex-direction:column;justify-content:center;gap:12px;padding:0 6px}
.fr .linha{display:flex;align-items:center;justify-content:space-between;gap:10px}
.fr .progresso{height:6px;border-radius:3px;background:#4a4a4f;overflow:hidden}
.fr .progresso i{display:block;height:100%;border-radius:3px;background:#3d94ff;transition:width .3s}
.fr .resultado{flex:1;min-height:0;display:flex;flex-direction:column}
.fr .resultado-topo{flex:none;display:flex;align-items:center;gap:6px;padding:9px 10px 9px 14px;border-bottom:1px solid var(--linha)}
.fr .resultado-topo .nome{flex:1;min-width:0;line-height:18px}
.fr .trechos{padding:8px 14px 10px;user-select:text}
.fr .trecho{display:grid;grid-template-columns:48px 1fr;padding:6px 0;line-height:21px}
.fr .trecho time{color:var(--texto-2);font-size:var(--t-13);font-variant-numeric:tabular-nums}
/* Configurações */
.fr .config{padding:0 0 4px}
.fr .config h3{font:600 var(--t-13)/18px var(--fonte-titulo);padding:4px 6px 7px}
.fr .config .caixa+h3{padding-top:16px}
.fr .campo{min-height:50px;padding:8px 12px;display:flex;flex-wrap:wrap;align-items:center;gap:12px;position:relative}
.fr .campo+.campo::before{content:"";position:absolute;left:41px;right:12px;top:0;height:1px;background:var(--linha)}
.fr .campo .rot{flex:1;min-width:0;display:flex;gap:11px;align-items:center}
.fr .campo .rot>svg{color:var(--texto-2)}
.fr .campo .abaixo{flex-basis:100%;padding-left:29px;margin-top:-8px}
.fr .seletor{width:166px;height:32px;padding:0 5px 0 12px;border-radius:8px;background:var(--botao);box-shadow:inset 0 0 0 1px #77777d;display:flex;align-items:center;justify-content:space-between;gap:6px;font-size:var(--t-13);flex:none;text-align:left}
.fr .seletor svg{width:20px;height:20px;border-radius:5px;background:var(--apoio);padding:2px}
.fr .seletor:hover,.fr .seletor[aria-expanded=true]{background:#5f5f65}
.fr .seletor:active{background:#434347}
.fr .seletor:disabled{background:#38383b;color:var(--desativado);box-shadow:none}.fr .seletor:disabled svg{background:#505055}
.fr .chave{width:40px;height:24px;border-radius:12px;padding:3px;display:flex;background:#66666c;box-shadow:inset 0 0 0 1.5px #9c9ca2}
.fr .chave::before{content:"";width:18px;height:18px;border-radius:50%;background:#fff;box-shadow:0 1px 2px rgba(0,0,0,.4)}
.fr .liga{border-radius:14px;padding:2px}
.fr [aria-checked=true]>.chave{background:var(--apoio);justify-content:flex-end;box-shadow:none}
.fr .liga:not(:disabled):hover .chave{outline:3px solid rgba(255,255,255,.18)}
.fr .liga:not(:disabled):active .chave::before{width:22px;border-radius:9px}
.fr .liga:disabled .chave{opacity:.45}
.fr .alerta{display:flex;gap:6px;color:var(--aviso);font-size:var(--t-12);line-height:16px}
.fr .bitrate{display:flex;align-items:center;gap:10px;width:230px;flex:none}
.fr .bitrate output{width:62px;text-align:right;font-weight:600;font-size:var(--t-13);white-space:nowrap}
.fr input[type=range]{appearance:none;-webkit-appearance:none;flex:1;min-width:0;height:22px;margin:0;background:none;cursor:pointer}
.fr input[type=range]::-webkit-slider-runnable-track{height:4px;border-radius:2px;background:linear-gradient(90deg,#3d94ff var(--p),#7b7b81 var(--p))}
.fr input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:18px;height:18px;border-radius:50%;background:#fff;margin-top:-7px;box-shadow:0 1px 3px rgba(0,0,0,.5)}
.fr input[type=range]:hover::-webkit-slider-thumb{box-shadow:0 0 0 4px rgba(255,255,255,.2)}
.fr input[type=range]:focus-visible{border-radius:6px}
/* ---------- Menus ---------- */
.fr .menu{position:absolute;z-index:5;padding:5px;border-radius:11px;background:#4a4a4f;box-shadow:0 12px 34px rgba(0,0,0,.6),inset 0 0 0 1px #6d6d73}
.fr .opcao{width:100%;min-height:30px;padding:5px 10px 5px 6px;border-radius:7px;display:flex;align-items:center;gap:6px;text-align:left;font-size:var(--t-13);line-height:18px}
.fr .opcao .marcado{width:16px;flex:none}
.fr .opcao .rot>*{display:block}.fr .opcao .peq{color:#dcdce1}
.fr .opcao:hover,.fr .opcao:focus{background:var(--apoio);outline:none}
.fr .opcao:focus .peq,.fr .opcao:hover .peq{color:#fff}
/* ---------- Diálogo ---------- */
.fr .veu{position:absolute;inset:0;z-index:6;background:rgba(14,14,15,.72);padding:8px;display:flex}
.fr .dialogo{flex:1;min-width:0;border-radius:14px;background:#323235;box-shadow:0 12px 40px rgba(0,0,0,.5),inset 0 0 0 1px #5a5a60;display:flex;flex-direction:column;overflow:hidden}
.fr .dialogo header{height:58px;flex:none;display:flex;align-items:center;padding:0 12px 0 18px}
.fr .dialogo h2{font:600 var(--t-15)/20px var(--fonte-titulo)}
.fr .dialogo header>div{flex:1}
.fr .busca{margin:0 12px 8px;height:36px;flex:none;border-radius:9px;background:#1f1f21;box-shadow:inset 0 0 0 1px var(--borda);display:flex;align-items:center;gap:9px;padding:0 11px;color:var(--texto-2)}
.fr .busca:hover{box-shadow:inset 0 0 0 1px #c4c4ca}
.fr .busca:focus-within{box-shadow:inset 0 0 0 2px #58a6ff,0 0 0 3px rgba(88,166,255,.25);outline:none}
.fr .busca input{flex:1;min-width:0;border:0;background:none;outline:none;color:var(--texto);padding:0}
.fr .busca input::placeholder{color:var(--texto-2);opacity:1}
.fr .busca.off{color:var(--desativado);box-shadow:inset 0 0 0 1px var(--linha)}
.fr .dialogo .rola{flex:1}
.fr .itens{padding:0 8px}
.fr .item{height:48px;padding:0 10px;border-radius:var(--raio-m);display:flex;align-items:center;gap:11px;cursor:pointer}
.fr .item:hover{background:#434347}
.fr .item[aria-selected=true]{background:var(--apoio)}
.fr .item[aria-selected=true] .peq{color:#fff}
.fr .item .meio{flex:1;min-width:0;line-height:18px}.fr .item .meio>*{display:block}
.fr .selo{height:20px;padding:0 8px;border-radius:10px;font-size:var(--t-12);line-height:20px;white-space:nowrap;flex:none;box-shadow:inset 0 0 0 1px var(--borda);color:#e6e6ea}
.fr .item[aria-selected=true] .selo:not(.rec){box-shadow:inset 0 0 0 1px #fff;color:#fff}
.fr .selo.rec{box-shadow:none;background:#54161d;color:#ffc2c6;display:flex;align-items:center;gap:6px}
.fr .selo.rec::before{content:"";width:7px;height:7px;border-radius:50%;background:var(--rec)}
.fr .dialogo footer{height:58px;flex:none;border-top:1px solid #4a4a4f;display:flex;align-items:center;justify-content:flex-end;gap:8px;padding:0 14px}
/* ---------- Ajustes do app ---------- */
html,body{margin:0;width:100%;height:100%;overflow:hidden;background:#242426;color-scheme:dark}
.fr [hidden]{display:none!important}
.fr svg,body>svg symbol{fill:none;stroke:currentColor;stroke-width:1.5;stroke-linecap:round;stroke-linejoin:round}
.fr .parte{display:flex;align-items:center;gap:10px;flex:1;min-width:0}
.fr .trancas{display:flex;align-items:center;gap:7px;color:#dcdce1;flex:none}
.fr .fechada{display:flex;align-items:center;gap:5px;color:var(--erro)}
.fr img.prog{object-fit:contain;background:none}
.fr .modelo .peq{font-weight:400}
.fr #updateRow{display:flex;gap:5px}
.fr #updateRow.novo{color:var(--texto)}
.fr #updateRow.erro,.fr #transcriptionNote.erro{color:var(--erro)}
.fr .numero{position:absolute;left:0;right:0;top:14px;text-align:center;font-size:10px;line-height:10px;font-weight:600;pointer-events:none}
.fr .opt[aria-expanded=true] .dica{display:none}
</style>
</head>
<body>
<svg width="0" height="0" style="position:absolute" aria-hidden="true">
<symbol id="i-fechar" viewBox="0 0 20 20"><path d="M5.5 5.5l9 9M14.5 5.5l-9 9"/></symbol>
<symbol id="i-minimizar" viewBox="0 0 20 20"><path d="M5 10h10"/></symbol>
<symbol id="i-fixar" viewBox="0 0 20 20"><path d="M12.3 2.8l4.9 4.9-2.1.7-2.9 2.9-.4 3.3-6.4-6.4 3.3-.4 2.9-2.9zM8.5 11.5l-5 5"/></symbol>
<symbol id="i-marca" viewBox="0 0 22 22"><circle cx="11" cy="11" r="7.5" stroke="#ff3b47" stroke-width="7"/><path d="M3.64 9.57A7.5 7.5 0 0 1 11.5 3.52" stroke="#5c1f27" stroke-width="7" stroke-linecap="butt"/></symbol>
<symbol id="i-pasta" viewBox="0 0 20 20"><path d="M2.5 6A1.5 1.5 0 0 1 4 4.5h3.6l2 2H16A1.5 1.5 0 0 1 17.5 8v6.5A1.5 1.5 0 0 1 16 16H4a1.5 1.5 0 0 1-1.5-1.5z"/></symbol>
<symbol id="i-tocar" viewBox="0 0 20 20"><path d="M7 4.8v10.4l8.5-5.2z" fill="currentColor" stroke="none"/></symbol>
<symbol id="i-mostrar" viewBox="0 0 20 20"><path d="M8 4.5H5A1.5 1.5 0 0 0 3.5 6v9A1.5 1.5 0 0 0 5 16.5h9a1.5 1.5 0 0 0 1.5-1.5v-3M11.5 3.5h5v5M16.5 3.5L10 10"/></symbol>
<symbol id="i-monitor" viewBox="0 0 20 20"><rect x="2.5" y="3.5" width="15" height="10.5" rx="1.8"/><path d="M7 17h6M10 14v3"/></symbol>
<symbol id="i-janela" viewBox="0 0 20 20"><rect x="2.5" y="3.5" width="15" height="13" rx="2"/><path d="M2.5 7.5h15M5.3 5.5h.01M7.5 5.5h.01"/></symbol>
<symbol id="i-regiao" viewBox="0 0 20 20"><path d="M3 6.5V4.5A1.5 1.5 0 0 1 4.5 3h2M13.5 3h2A1.5 1.5 0 0 1 17 4.5v2M17 13.5v2a1.5 1.5 0 0 1-1.5 1.5h-2M6.5 17h-2A1.5 1.5 0 0 1 3 15.5v-2M9 3h2M9 17h2M3 9v2M17 9v2"/></symbol>
<symbol id="i-mic" viewBox="0 0 20 20"><rect x="7.25" y="2.5" width="5.5" height="9.5" rx="2.75"/><path d="M4.5 9.5a5.5 5.5 0 0 0 11 0M10 15v2.5"/></symbol>
<symbol id="i-mic-off" viewBox="0 0 20 20"><path d="M12.75 7.5V5.25a2.75 2.75 0 0 0-5.3-1M7.25 7.25v2a2.75 2.75 0 0 0 4.2 2.35M4.5 9.5a5.5 5.5 0 0 0 9 4.25M15.5 9.5a5.5 5.5 0 0 1-.3 1.8M10 15v2.5M3 3l14 14"/></symbol>
<symbol id="i-som" viewBox="0 0 20 20"><path d="M3 7.8v4.4h2.8L10 15.5v-11L5.8 7.8zM12.8 7.5a3.6 3.6 0 0 1 0 5M15 5.2a6.8 6.8 0 0 1 0 9.6"/></symbol>
<symbol id="i-som-off" viewBox="0 0 20 20"><path d="M3 7.8v4.4h2.8L10 15.5v-11L5.8 7.8zM13 8l4 4M17 8l-4 4"/></symbol>
<symbol id="i-erro" viewBox="0 0 20 20"><path d="M7 2.8h6L17.2 7v6L13 17.2H7L2.8 13V7zM10 6.5v4.2M10 13.5h.01"/></symbol>
<symbol id="i-trava" viewBox="0 0 20 20"><rect x="4.5" y="9" width="11" height="7.5" rx="1.8"/><path d="M7 9V6.5a3 3 0 0 1 6 0V9"/></symbol>
<symbol id="i-pausa" viewBox="0 0 20 20"><path d="M7 5v10M13 5v10" stroke-width="3"/></symbol>
<symbol id="i-parar" viewBox="0 0 20 20"><rect x="5" y="5" width="10" height="10" rx="1.8" fill="currentColor" stroke="none"/></symbol>
<symbol id="i-busca" viewBox="0 0 20 20"><circle cx="9" cy="9" r="5.5"/><path d="M13 13l4 4"/></symbol>
)HTML"
LR"HTML(<symbol id="i-video" viewBox="0 0 20 20"><rect x="2.5" y="4" width="15" height="12" rx="2.2"/><path d="M8.5 7.6v4.8l4-2.4z" fill="currentColor" stroke="none"/></symbol>
<symbol id="i-enviar" viewBox="0 0 20 20"><path d="M10 13V3.5M6.5 7L10 3.5 13.5 7M3.5 12.5v2A1.5 1.5 0 0 0 5 16h10a1.5 1.5 0 0 0 1.5-1.5v-2"/></symbol>
<symbol id="i-baixar" viewBox="0 0 20 20"><path d="M10 3.5V13M6.5 9.5L10 13l3.5-3.5M3.5 16.5h13"/></symbol>
<symbol id="i-chip" viewBox="0 0 20 20"><rect x="5" y="5" width="10" height="10" rx="1.5"/><path d="M8 2.5V5M12 2.5V5M8 15v2.5M12 15v2.5M2.5 8H5M2.5 12H5M15 8h2.5M15 12h2.5"/></symbol>
<symbol id="i-setas" viewBox="0 0 20 20"><path d="M6.5 8L10 4.5 13.5 8M6.5 12l3.5 3.5 3.5-3.5"/></symbol>
<symbol id="i-camera" viewBox="0 0 20 20"><rect x="2.5" y="5.5" width="10" height="9" rx="2"/><path d="M12.5 9l5-2.5v7l-5-2.5"/></symbol>
<symbol id="i-estrela" viewBox="0 0 20 20"><path d="M10 2.8l2.2 4.6 5 .7-3.6 3.5.9 5L10 14.2l-4.5 2.4.9-5L2.8 8.1l5-.7z"/></symbol>
<symbol id="i-ligar" viewBox="0 0 20 20"><path d="M10 3v6.5M6 5.3a6.5 6.5 0 1 0 8 0"/></symbol>
<symbol id="i-atualizar" viewBox="0 0 20 20"><path d="M16.5 10a6.5 6.5 0 1 1-1.9-4.6L16.5 7.3M16.5 3.5v3.8h-3.8"/></symbol>
<symbol id="i-certo" viewBox="0 0 20 20"><path d="M4.5 10.5l3.5 3.5 7.5-8"/></symbol>
<symbol id="i-aviso" viewBox="0 0 20 20"><path d="M10 3.2L17.5 16h-15zM10 8v3.5M10 13.7h.01"/></symbol>
</svg>
<div class="fr" id="app">
<div class="barra" data-drag>
<div class="botoes">
<button class="bola-j" id="hide" aria-label="Fechar para a bandeja" title="Fechar para a bandeja"><svg width="14" height="14" aria-hidden="true"><use href="#i-fechar"/></svg></button>
<button class="bola-j" id="minimize" aria-label="Minimizar" title="Minimizar"><svg width="14" height="14" aria-hidden="true"><use href="#i-minimizar"/></svg></button>
<button class="bola-j" id="pin" aria-label="Fixar no topo" title="Fixar no topo" aria-pressed="false"><svg width="14" height="14" aria-hidden="true"><use href="#i-fixar"/></svg></button>
</div>
<div class="abas" role="tablist" aria-label="Seções">
<button class="aba" role="tab" id="aba-files" data-tab="files" aria-controls="files" aria-selected="true">Arquivos</button>
<button class="aba" role="tab" id="aba-transcription" data-tab="transcription" aria-controls="transcription" aria-selected="false" tabindex="-1">Transcrição</button>
<button class="aba" role="tab" id="aba-settings" data-tab="settings" aria-controls="settings" aria-selected="false" tabindex="-1">Configurações<span id="updateDot" hidden><span class="novidade" title="Atualização disponível"></span><span class="so-leitor">, atualização disponível</span></span></button>
</div>
</div>
<div class="marca" data-drag><svg width="17" height="17" aria-hidden="true"><use href="#i-marca"/></svg><b>Fast Record</b><span class="peq">v__FASTRECORD_VERSION__</span>
<span class="dir"><button class="btn txt" id="openFolderTop" hidden><svg width="16" height="16" aria-hidden="true"><use href="#i-pasta"/></svg>Abrir pasta de gravações</button><span class="privado peq" id="privacyNote" hidden><svg width="14" height="14" aria-hidden="true"><use href="#i-trava"/></svg>O vídeo não sai deste computador</span></span></div>

<div class="conteudo" id="files" role="tabpanel" aria-labelledby="aba-files">
<div class="caixa rola" id="recordingBox" hidden><ul class="lista" id="recordingList" role="listbox" aria-label="Gravações"></ul></div>
<div class="vazio" id="recordingEmpty"><span class="simb"><svg width="36" height="36" aria-hidden="true"><use href="#i-video"/></svg></span><p class="forte" style="font-size:15px">Nenhuma gravação ainda</p><p class="peq" style="max-width:250px">Seus vídeos aparecerão aqui depois da primeira captura.</p><button class="btn sec" id="openFolderEmpty"><svg width="16" height="16" aria-hidden="true"><use href="#i-pasta"/></svg>Abrir pasta de gravações</button></div>
</div>

<div class="conteudo" id="transcription" role="tabpanel" aria-labelledby="aba-transcription" hidden>
<div class="trans" id="transcriptionSetup">
<div class="soltar" id="videoDrop">
<span class="simb" id="dropIcon"><svg width="38" height="38" aria-hidden="true"><use href="#i-enviar"/></svg></span>
<span style="color:var(--erro)" id="dropErrorIcon" hidden><svg width="34" height="34" aria-hidden="true"><use href="#i-erro"/></svg></span>
<span class="forte" id="dropTitle">Arraste seu vídeo para cá</span>
<span class="msg-erro" id="dropError" style="font-size:14px;padding:0 24px" role="alert" hidden></span>
<button class="btn pri" id="transcriptionBrowse">Escolher vídeo</button>
</div>
<div class="caixa video" id="videoCard" hidden><svg width="18" height="18" aria-hidden="true"><use href="#i-video"/></svg><span class="corta" id="transcriptionFileName"></span><button class="btn txt" id="transcriptionChange">Trocar vídeo</button></div>
<div class="modelos-t" id="modelTitle">Qualidade</div>
<div class="modelos" id="modelOptions" role="radiogroup" aria-labelledby="modelTitle">
<button class="modelo" role="radio" data-value="tiny" aria-checked="false">Rápida<span class="peq">~75 MiB</span></button>
<button class="modelo" role="radio" data-value="base" aria-checked="true">Equilibrada<span class="peq">~142 MiB</span></button>
<button class="modelo" role="radio" data-value="small" aria-checked="false">Mais precisa<span class="peq">~466 MiB</span></button>
</div>
<div class="andamento" id="transcriptionReady" style="padding:0" hidden>
<button class="btn pri larga" id="transcriptionModelAction" hidden><svg width="16" height="16" aria-hidden="true"><use href="#i-baixar"/></svg><span id="modelActionLabel">Baixar modelo</span></button>
<button class="btn pri larga" id="transcriptionStart" hidden>Transcrever vídeo</button>
<p class="peq" id="transcriptionNote" role="status" style="text-align:center"></p>
</div>
<div class="andamento" id="transcriptionBusy" hidden>
<div class="linha"><span class="forte" id="progressLabel"></span><span class="forte num" id="progressValue">0%</span></div>
<div class="progresso" id="transcriptionProgress" role="progressbar" aria-labelledby="progressLabel" aria-valuemin="0" aria-valuemax="100" aria-valuenow="0"><i></i></div>
<div class="linha"><span class="peq num" id="progressNote"></span><button class="btn sec" id="transcriptionCancel">Cancelar</button></div>
</div>
<div class="vazio" id="transcriptionSilent" hidden><span class="simb"><svg width="34" height="34" aria-hidden="true"><use href="#i-mic-off"/></svg></span><p style="max-width:290px" role="status">Whisper terminou, mas não encontrou fala neste vídeo.</p><button class="btn pri" id="transcriptionRetry">Escolher outro vídeo</button></div>
</div>
<div class="caixa resultado" id="transcriptOutput" hidden>
<div class="resultado-topo"><div class="nome"><div class="forte corta" id="transcriptName"></div><div class="peq corta" id="transcriptNote" role="status"></div></div>
<button class="ico" id="transcriptionAnother" aria-label="Transcrever outro vídeo" title="Transcrever outro vídeo"><svg width="18" height="18" aria-hidden="true"><use href="#i-enviar"/></svg></button><button class="btn sec" id="transcriptionExport">Exportar SRT</button><button class="btn pri" id="transcriptionCopy">Copiar texto</button></div>
<div class="rola" role="region" aria-label="Texto da transcrição" tabindex="0"><div class="trechos" id="transcriptSegments"></div></div>
</div>
</div>

<div class="conteudo" id="settings" role="tabpanel" aria-labelledby="aba-settings" hidden>
<div class="rola" id="settingsScroll" style="flex:1"><div class="config">
<h3>Vídeo</h3><div class="caixa">
<div class="campo"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-chip"/></svg><div>Encoder</div></div><button class="seletor" id="engineSelect" data-label="Encoder"></button><div class="abaixo"><div class="peq" id="capability"></div><div class="alerta" id="capabilityAlert" role="alert" hidden><svg width="15" height="15" aria-hidden="true"><use href="#i-aviso"/></svg><span id="capabilityAlertText"></span></div></div></div>
<div class="campo"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-video"/></svg><div><div>Codec</div><div class="peq" id="codecNote"></div></div></div><button class="seletor" id="codecSelect" data-label="Codec"></button></div>
<div class="campo"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-monitor"/></svg><div>Resolução</div></div><button class="seletor" id="resolutionSelect" data-label="Resolução"></button></div>
<div class="campo"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-camera"/></svg><div>FPS</div></div><button class="seletor" id="fpsSelect" data-label="FPS"></button></div>
<div class="campo"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-estrela"/></svg><div>Bitrate</div></div><div class="bitrate"><input type="range" id="bitrate" min="4" max="80" value="20" aria-label="Bitrate em Mbps"><output class="num" id="bitrateValue" for="bitrate">20 Mbps</output></div></div>
<div class="campo" id="savedScreen" hidden><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-monitor"/></svg><div><div>Tela gravada</div><div class="peq">A última escolha é reutilizada</div></div></div><button class="btn sec" id="forgetScreen">Escolher outra</button></div>
</div><h3>Aplicativo</h3><div class="caixa">
<div class="campo"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-pasta"/></svg><div><div>Destino dos vídeos</div><div class="peq" id="folderNote">Pasta Vídeos do Windows</div></div></div><button class="btn sec" id="openFolderSettings">Abrir pasta</button></div>
<div class="campo"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-ligar"/></svg><div><div id="startupTitle">Iniciar com o Windows</div><div class="peq" id="startupNote">Abre o Fast Record na bandeja ao entrar no Windows</div></div></div><button class="liga" id="startWithWindows" role="switch" aria-checked="false" aria-labelledby="startupTitle"><span class="chave"></span></button></div>
<div class="campo" id="updateField"><div class="rot"><svg width="18" height="18" aria-hidden="true"><use href="#i-atualizar"/></svg><div style="min-width:0"><div>Atualizações</div><div class="peq" id="updateRow" role="status"><svg width="15" height="15" id="updateErrorIcon" aria-hidden="true" hidden><use href="#i-erro"/></svg><span id="updateStatus"></span></div></div></div><button class="btn sec" id="updateAction">Verificar</button></div>
</div></div></div>
</div>

<div class="doca">
<div class="parte" id="dockIdle">
<div class="grupo" id="areaSelect" role="radiogroup" aria-label="Área da tela">
<button class="opt" id="monitorButton" role="radio" data-value="monitor" aria-checked="true" aria-label="Tela inteira: Grava tudo o que aparece no monitor"><svg width="23" height="23" aria-hidden="true"><use href="#i-monitor"/></svg><span class="numero num" id="monitorNumber" aria-hidden="true" hidden></span><span class="dica" aria-hidden="true"><span class="forte">Tela inteira</span><span class="peq">Grava tudo o que aparece no monitor</span></span></button>
)HTML"
LR"HTML(<button class="opt" role="radio" data-value="window" aria-checked="false" aria-label="Janela: Grava só um programa aberto"><svg width="23" height="23" aria-hidden="true"><use href="#i-janela"/></svg><span class="dica" aria-hidden="true"><span class="forte">Janela</span><span class="peq">Grava só um programa aberto</span></span></button>
<button class="opt" role="radio" data-value="region" aria-checked="false" aria-label="Região: Grava a parte da tela que você marcar"><svg width="23" height="23" aria-hidden="true"><use href="#i-regiao"/></svg><span class="dica" aria-hidden="true"><span class="forte">Região</span><span class="peq">Grava a parte da tela que você marcar</span></span></button>
</div><span class="fio"></span>
<div class="grupo" style="gap:4px">
<button class="opt" id="mic" role="switch" aria-checked="false" aria-label="Microfone"><svg width="21" height="21" aria-hidden="true"><use href="#i-mic-off"/></svg><span class="dica" aria-hidden="true"><span class="forte">Microfone</span><span class="peq">Desligado</span></span></button>
<button class="opt" id="systemAudio" role="switch" aria-checked="false" aria-label="Áudio do PC"><svg width="21" height="21" aria-hidden="true"><use href="#i-som-off"/></svg><span class="dica" aria-hidden="true"><span class="forte">Áudio do PC</span><span class="peq">Desligado</span></span></button>
</div><span class="fio"></span>
<button class="btn rec gravar" id="record"><span class="bola"></span>Gravar tela</button>
</div>
<div class="parte" id="dockLive" hidden>
<div class="esq"><div class="estado" role="status"><span class="ponto" id="liveDot"></span><span class="pausa" id="livePaused" hidden><svg width="13" height="13" aria-hidden="true"><use href="#i-pausa"/></svg>Pausado</span><img class="prog mini" id="targetIcon" alt="" hidden><span class="prog mini inicial" id="targetInitial" aria-hidden="true" hidden></span><span id="liveLabel"></span><span class="fechada" id="targetClosed" role="alert" hidden><svg width="15" height="15" aria-hidden="true"><use href="#i-erro"/></svg>Janela fechada</span></div>
<div class="linha-tempo"><div class="tempo" id="elapsed" role="timer">00:00:00</div><button class="btn sec trocar" id="targetSwitch" hidden>Trocar</button></div></div>
<div class="trancas" title="Travados durante a gravação"><div class="travados"><span id="lockedMic"><svg width="15" height="15" aria-hidden="true"><use href="#i-mic"/></svg><span><span class="so-leitor">Microfone </span><span class="valor"></span></span></span><span id="lockedAudio"><svg width="15" height="15" aria-hidden="true"><use href="#i-som"/></svg><span><span class="so-leitor">Áudio do PC </span><span class="valor"></span></span></span></div><svg width="14" height="14" aria-hidden="true"><use href="#i-trava"/></svg></div>
<span class="fio"></span>
<button class="redondo" id="pause" aria-label="Pausar" title="Pausar"><svg width="22" height="22" aria-hidden="true"><use href="#i-pausa"/></svg></button>
<button class="redondo claro" id="stop" aria-label="Parar" title="Parar"><svg width="24" height="24" aria-hidden="true"><use href="#i-parar"/></svg></button>
</div>
<div class="parte" id="dockError" hidden><div class="falha" role="alert"><svg width="24" height="24" aria-hidden="true"><use href="#i-erro"/></svg><span>Não foi possível<br>iniciar a gravação.</span></div><button class="btn rec gravar" id="recordRetry" style="flex:none;padding:0 18px"><span class="bola"></span>Tentar de novo</button></div>
</div>

<div class="menu" id="menu" role="listbox" hidden></div>
<div class="veu" id="windowPicker" hidden><div class="dialogo" role="dialog" aria-modal="true" aria-labelledby="pickerTitle">
<header data-drag><div><h2 id="pickerTitle">Escolha a janela</h2><p class="peq" id="pickerCount"></p></div><button class="ico" id="pickerClose" aria-label="Fechar" title="Fechar"><svg width="18" height="18" aria-hidden="true"><use href="#i-fechar"/></svg></button></header>
<label class="busca" id="pickerSearchBox"><svg width="18" height="18" aria-hidden="true"><use href="#i-busca"/></svg><input type="text" id="pickerSearch" placeholder="Buscar por janela ou programa" aria-label="Buscar por janela ou programa" aria-controls="pickerList" autocomplete="off" spellcheck="false"></label>
<div class="rola" id="pickerScroll"><div class="itens" id="pickerList" role="listbox" aria-label="Janelas abertas"></div></div>
<div class="vazio" id="pickerEmpty" hidden><span class="simb"><svg width="32" height="32" aria-hidden="true"><use id="pickerEmptyIcon" href="#i-busca"/></svg></span><p class="forte" id="pickerEmptyText"></p></div>
<footer><button class="btn sec" id="pickerCancel">Cancelar</button><button class="btn rec" id="pickerRecord">Gravar janela</button></footer>
</div></div>
</div>
<script>
const send=m=>window.chrome?.webview?.postMessage(m);
const $=id=>document.getElementById(id);
const setText=(node,text)=>{if(node.textContent!==text)node.textContent=text};
const setIcon=(node,name)=>node.querySelector('use').setAttribute('href','#i-'+name);
const icon=(name,size)=>{const ns='http://www.w3.org/2000/svg',svg=document.createElementNS(ns,'svg'),use=document.createElementNS(ns,'use');svg.setAttribute('width',size);svg.setAttribute('height',size);svg.setAttribute('aria-hidden','true');use.setAttribute('href','#i-'+name);svg.append(use);return svg};
const make=(tag,className,text)=>{const node=document.createElement(tag);if(className)node.className=className;if(text!==undefined)node.textContent=text;return node};
const pad=value=>String(value).padStart(2,'0');
/* No Linux o app define esta variável antes da página; no Windows ela não existe. */
const platform=window.fastRecordPlatform||{};
Object.entries(platform.texts||{}).forEach(([id,text])=>setText($(id),text));
(platform.hidden||[]).forEach(id=>$(id).hidden=true);
const revealPlace=platform.revealPlace||'no Explorer';

document.querySelectorAll('[data-drag]').forEach(area=>area.addEventListener('pointerdown',e=>{if(e.button===0&&!e.target.closest('button'))send('drag')}));
$('hide').onclick=()=>send('hide');
$('minimize').onclick=()=>send('minimize');
$('pin').onclick=()=>send('pin');
['openFolderTop','openFolderEmpty','openFolderSettings'].forEach(id=>$(id).onclick=()=>send('open-folder'));

/* Abas */
const tabs=[...document.querySelectorAll('.aba')];
let activeTab='files',hasRecordings=false;
const paintBrandRow=()=>{$('openFolderTop').hidden=activeTab!=='files'||!hasRecordings;$('privacyNote').hidden=activeTab!=='transcription'};
const showTab=tab=>{
  activeTab=tab.dataset.tab;closeMenu();clearStartError();
  tabs.forEach(x=>{const on=x===tab;x.setAttribute('aria-selected',String(on));x.tabIndex=on?0:-1;$(x.dataset.tab).hidden=!on});
  paintBrandRow();
  if(activeTab==='files')send('refresh-recordings');
  if(activeTab==='transcription')send('refresh-transcription');
};
const stepFocus=(list,event,move)=>{
  const keys={ArrowRight:1,ArrowDown:1,ArrowLeft:-1,ArrowUp:-1};
  const index=list.indexOf(document.activeElement);
  if(index<0||!(event.key in keys))return;
  event.preventDefault();
  const next=list[(index+keys[event.key]+list.length)%list.length];
  next.focus();move(next);
};
tabs.forEach(tab=>tab.onclick=()=>showTab(tab));
document.querySelector('.abas').addEventListener('keydown',e=>stepFocus(tabs,e,showTab));

/* Gravações: a lista só é refeita quando muda, para não perder foco nem rolagem. */
const recordingList=$('recordingList');
let recordingsKey='',selectedRecording='';
const recordingRows=()=>[...recordingList.children];
const selectRecording=(row,focus)=>{
  selectedRecording=row?row.dataset.path:'';
  recordingRows().forEach((x,i)=>{const on=x===row;x.setAttribute('aria-selected',String(on));x.tabIndex=on||(!row&&i===0)?0:-1});
  if(row&&focus){row.focus();row.scrollIntoView({block:'nearest'})}
};
const recordingRow=item=>{
  const path=item.path||'',when=item.time||'Gravação',row=make('li','arq');
  row.setAttribute('role','option');row.dataset.path=path;row.title=item.name||'';
  const play=make('button','ico tocar');play.title='Reproduzir';play.tabIndex=-1;play.setAttribute('aria-label','Reproduzir '+when);play.append(icon('tocar',18));play.onclick=()=>send('open-recording:'+path);
  const middle=make('div','meio');middle.append(make('div','forte num',when),make('div','peq corta',item.name||''));
  const end=make('div','fim num');end.append(make('div','',item.duration||'–'),make('div','peq',item.size||''));
  const reveal=make('button','ico');reveal.title='Mostrar '+revealPlace;reveal.tabIndex=-1;reveal.setAttribute('aria-label','Mostrar '+when+' '+revealPlace);reveal.append(icon('mostrar',17));reveal.onclick=()=>send('show-recording:'+path);
  row.append(play,middle,end,reveal);
  row.onclick=()=>selectRecording(row,false);
  row.ondblclick=e=>{if(!e.target.closest('button'))send('open-recording:'+path)};
  return row;
};
const renderRecordings=items=>{
  const recordings=Array.isArray(items)?items:[],key=JSON.stringify(recordings);
  if(key===recordingsKey)return;
  recordingsKey=key;hasRecordings=recordings.length>0;
  recordingList.replaceChildren(...recordings.map(recordingRow));
  selectRecording(recordingRows().find(x=>x.dataset.path===selectedRecording)||null,false);
  $('recordingBox').hidden=!hasRecordings;$('recordingEmpty').hidden=hasRecordings;paintBrandRow();
};
recordingList.addEventListener('keydown',e=>{
  const rows=recordingRows(),index=rows.indexOf(document.activeElement);
  if(index<0)return;
  const jump={ArrowDown:index+1,ArrowUp:index-1,Home:0,End:rows.length-1}[e.key];
  if(jump!==undefined){e.preventDefault();selectRecording(rows[Math.max(0,Math.min(rows.length-1,jump))],true)}
  else if(e.key==='Enter'){e.preventDefault();send((e.ctrlKey?'show-recording:':'open-recording:')+rows[index].dataset.path)}
});

/* Menus de escolha */
const choices={
  engineSelect:platform.engines||[['auto','Automático'],['nvenc','NVENC · NVIDIA'],['amf','AMF · AMD'],['qsv','QSV · Intel'],['software','Software · CPU']],
  codecSelect:[['h264','H.264','Mais compatível'],['av1','AV1','Menor tamanho']],
  resolutionSelect:[['1280x720','720p'],['1920x1080','1080p'],['2560x1440','1440p'],['3840x2160','4K']],
  fpsSelect:[['24','24'],['30','30'],['60','60'],['120','120']],
};
const menu=$('menu');
let menuOwner=null;
function closeMenu(refocus){
  if(!menuOwner)return;
  const owner=menuOwner;menuOwner=null;menu.hidden=true;owner.setAttribute('aria-expanded','false');
  if(refocus)owner.focus();
}
/* Cada item é [valor, texto, nota]; largura 0 acompanha o botão. */
const openMenu=(trigger,title,items,current,width,onPick)=>{
  closeMenu();menuOwner=trigger;trigger.setAttribute('aria-expanded','true');menu.setAttribute('aria-label',title);
  menu.replaceChildren(...items.map(([value,text,note])=>{
    const on=value===current,option=make('button','opcao'),mark=make('span','marcado'),copy=make('span','rot');
    option.setAttribute('role','option');option.setAttribute('aria-selected',String(on));
    if(on)mark.append(icon('certo',16));
    copy.append(make('span','',text));if(note)copy.append(make('span','peq',note));
    option.append(mark,copy);option.onclick=()=>{closeMenu(true);onPick(value)};
    return option;
  }));
  menu.hidden=false;
  const app=$('app').getBoundingClientRect(),box=trigger.getBoundingClientRect();
)HTML"
LR"HTML(  menu.style.width=(width||box.width)+'px';menu.style.left=box.left-app.left+'px';
  const below=box.bottom-app.top+5,above=box.top-app.top-menu.offsetHeight-5;
  menu.style.top=(below+menu.offsetHeight>app.height-12&&above>8?above:Math.min(below,app.height-menu.offsetHeight-12))+'px';
  (menu.querySelector('[aria-selected=true]')||menu.firstChild).focus();
};
const selectControl=(id,onChange)=>{
  const trigger=$(id),label=make('span');
  trigger.append(label,icon('setas',20));
  trigger.setAttribute('aria-haspopup','listbox');trigger.setAttribute('aria-expanded','false');
  const set=value=>{
    const option=choices[id].find(x=>x[0]===String(value))||choices[id][0];
    trigger.dataset.value=option[0];setText(label,option[1]);trigger.setAttribute('aria-label',trigger.dataset.label+': '+option[1]);
  };
  const open=()=>openMenu(trigger,trigger.dataset.label,choices[id],trigger.dataset.value,0,value=>{set(value);onChange(value)});
  trigger.onclick=()=>menuOwner===trigger?closeMenu(true):open();
  trigger.addEventListener('keydown',e=>{if(e.key==='ArrowDown'||e.key==='ArrowUp'){e.preventDefault();open()}});
  set(choices[id][0][0]);
  return{set};
};
menu.addEventListener('keydown',e=>{
  if(e.key==='Escape'){e.preventDefault();closeMenu(true)}else if(e.key==='Tab')closeMenu(true);
  else stepFocus([...menu.children],e,()=>{});
});
menu.addEventListener('pointermove',e=>{const option=e.target.closest('.opcao');if(option&&option!==document.activeElement)option.focus()});
document.addEventListener('pointerdown',e=>{if(menuOwner&&!menu.contains(e.target)&&!menuOwner.contains(e.target))closeMenu()});
$('settingsScroll').addEventListener('scroll',()=>closeMenu());
window.addEventListener('blur',()=>closeMenu());
const engineControl=selectControl('engineSelect',value=>send('engine:'+value));
const codecControl=selectControl('codecSelect',value=>send('codec:'+value));
const resolutionControl=selectControl('resolutionSelect',value=>send('resolution:'+value));
const fpsControl=selectControl('fpsSelect',value=>send('fps:'+value));

/* Configurações */
const bitrateSlider=$('bitrate');
let bitrateDragging=false;
const paintBitrate=value=>{const safe=Math.max(4,Math.min(80,Number(value)||20));bitrateSlider.value=String(safe);setText($('bitrateValue'),safe+' Mbps');bitrateSlider.style.setProperty('--p',`calc(9px + (100% - 18px) * ${(safe-4)/76})`)};
bitrateSlider.addEventListener('input',()=>{bitrateDragging=true;paintBitrate(bitrateSlider.value)});
bitrateSlider.addEventListener('change',()=>{bitrateDragging=false;send('bitrate:'+bitrateSlider.value)});
$('startWithWindows').onclick=()=>send('toggle-start-with-windows');
$('forgetScreen').onclick=()=>send('forget-screen');
let updateAvailable=false;
$('updateAction').onclick=()=>send(updateAvailable?'download-update':'check-updates');
const renderSettings=s=>{
  engineControl.set(s.engine);codecControl.set(s.codec);resolutionControl.set(s.resolution);fpsControl.set(s.fps);
  if(!bitrateDragging)paintBitrate(s.bitrate);
  const av1=s.codec==='av1',blocked=av1&&!platform.engines&&s.engine!=='nvenc'&&s.engine!=='amf',capability=s.capability||'';
  setText($('codecNote'),av1?'Menor tamanho':'Mais compatível');
  const alertText=blocked?(capability.startsWith('AV1 ')?capability:'AV1 requer NVENC ou AMF compatível; selecione um deles após atualizar o driver, se necessário.'):capability.includes(' Selecione ')?capability:'';
  setText($('capabilityAlertText'),alertText);setText($('capability'),capability);
  $('capabilityAlert').hidden=!alertText;$('capability').hidden=Boolean(alertText);
  $('startWithWindows').setAttribute('aria-checked',String(Boolean(s.startWithWindows)));
  $('savedScreen').hidden=!s.savedScreen;
  updateAvailable=Boolean(s.updateAvailable);
  const status=(s.updateStatus||'Status indisponível').replace(/(v[\d.]*\d)\.$/,'$1'),failed=!s.updateBusy&&!updateAvailable&&!/^(Fast Record atualizado|Verificando|Baixando|Status)/.test(status);
  setText($('updateStatus'),status);$('updateErrorIcon').toggleAttribute('hidden',!failed);
  $('updateRow').classList.toggle('erro',failed);$('updateRow').classList.toggle('novo',updateAvailable&&!s.updateBusy);
  const action=$('updateAction');setText(action,updateAvailable?'Atualizar':'Verificar');action.disabled=Boolean(s.updateBusy);
  action.className='btn '+(updateAvailable&&!s.updateBusy?'pri':'sec');$('updateDot').hidden=!updateAvailable;
};

/* Doca de gravação */
const areaButtons=[...document.querySelectorAll('#areaSelect .opt')];
const pickArea=button=>{paintArea(button.dataset.value);send('area:'+button.dataset.value)};
const paintArea=area=>areaButtons.forEach(x=>{const on=x.dataset.value===area;x.setAttribute('aria-checked',String(on));x.tabIndex=on?0:-1});
areaButtons.forEach(button=>button.onclick=()=>{
  if(button!==$('monitorButton')||monitors.length<2)return pickArea(button);
  if(menuOwner===button)return closeMenu(true);
  pickArea(button);
  openMenu(button,'Monitor que será gravado',monitors.map((m,i)=>[m.id,'Monitor '+(i+1)+(m.name?' · '+m.name:''),(m.primary?'Principal · ':'')+m.width+'×'+m.height]),monitors.find(m=>m.selected)?.id,240,id=>send('monitor:'+id));
});
/* Com um monitor só, o botão continua direto: sem número e sem menu. */
let monitors=[];
const renderMonitors=items=>{
  monitors=Array.isArray(items)?items:[];
  const several=monitors.length>1,index=monitors.findIndex(m=>m.selected),chosen=monitors[index],button=$('monitorButton');
  const note=several&&chosen?'Monitor '+(index+1)+(chosen.name?' · '+chosen.name:''):'Grava tudo o que aparece no monitor';
  $('monitorNumber').hidden=!several||!chosen;setText($('monitorNumber'),String(index+1));
  setText(button.querySelector('.dica .peq'),note);button.setAttribute('aria-label','Tela inteira: '+note);
  if(several)button.setAttribute('aria-haspopup','listbox');else button.removeAttribute('aria-haspopup');
  return several&&chosen?'Gravando o monitor '+(index+1):'Gravando a tela inteira';
};
$('areaSelect').addEventListener('keydown',e=>stepFocus(areaButtons,e,pickArea));
$('mic').onclick=()=>send('toggle-mic');
$('systemAudio').onclick=()=>send('toggle-system-audio');
$('record').onclick=()=>send('record');
$('recordRetry').onclick=()=>{clearStartError();send('record')};
$('pause').onclick=()=>send('pause');
$('stop').onclick=()=>send('stop');
$('targetSwitch').onclick=()=>send('switch-window');
let recording=false,startError=false,startErrorTimer=0;
const paintDock=()=>{$('dockLive').hidden=!recording;$('dockError').hidden=recording||!startError;$('dockIdle').hidden=recording||startError};
function clearStartError(){clearTimeout(startErrorTimer);if(!startError)return;startError=false;paintDock()}
/* O aviso some sozinho para devolver a escolha de tela, janela ou região. */
const showStartError=message=>{startError=true;$('dockError').title=message||'';paintDock();clearTimeout(startErrorTimer);startErrorTimer=setTimeout(clearStartError,10000)};
const paintSource=(id,on,name)=>{const button=$(id);button.setAttribute('aria-checked',String(on));setIcon(button,on?name:name+'-off');setText(button.querySelector('.dica .peq'),on?'Ligado':'Desligado')};
const paintLocked=(id,on,name,label,compact)=>{const row=$(id),value=on?'Ligado':'Desligado';setIcon(row,on?name:name+'-off');setText(row.querySelector('.valor'),value);row.lastElementChild.classList.toggle('so-leitor',compact);row.title=label+': '+value.toLowerCase()+', travado durante a gravação'};
const formatElapsed=seconds=>{const total=Math.max(0,Math.floor(Number(seconds)||0));return[Math.floor(total/3600),Math.floor(total%3600/60),total%60].map(pad).join(':')};
const renderDock=s=>{
  const paused=Boolean(s.paused),target=s.recording?s.target:null,closed=Boolean(target&&target.closed);
  if(s.recording&&!recording&&menuOwner===$('monitorButton'))closeMenu();
  recording=Boolean(s.recording);if(recording)clearStartError();
  const screenLabel=renderMonitors(s.monitors);paintDock();paintArea(s.area);
  $('app').classList.toggle('pausado',recording&&paused);
  paintSource('mic',Boolean(s.microphone),'mic');paintSource('systemAudio',Boolean(s.systemAudio),'som');
  paintLocked('lockedMic',Boolean(s.microphone),'mic','Microfone',Boolean(target));paintLocked('lockedAudio',Boolean(s.systemAudio),'som','Áudio do PC',Boolean(target));
  setText($('elapsed'),formatElapsed(s.elapsedSeconds));
  $('liveDot').hidden=paused;$('livePaused').hidden=!paused;$('targetClosed').hidden=!closed;
  const picture=$('targetIcon'),letter=$('targetInitial'),label=$('liveLabel'),named=Boolean(target)&&!closed;
  picture.hidden=!named||!target.icon;letter.hidden=!named||Boolean(target.icon);
  if(named&&target.icon&&picture.getAttribute('src')!==target.icon)picture.src=target.icon;
  if(named)setText(letter,(target.app||target.title||'?').trim().charAt(0).toUpperCase());
  const name=named?(target.app&&!target.title.includes(target.app)?target.app+' · '+target.title:target.title):'';
  label.hidden=closed||(paused&&!named);label.classList.toggle('corta',named);
  setText(label,named?name:s.area==='region'?'Gravando uma região':screenLabel);label.title=name;
  const change=$('targetSwitch');change.hidden=!target;change.className='btn trocar '+(closed?'pri':'sec');
  change.title=closed?'A janela gravada foi fechada. Clique para escolher outra.':'Trocar a janela gravada';
  const pause=$('pause'),action=paused?'Continuar':'Pausar';
  pause.classList.toggle('vermelho',paused);pause.querySelector('svg').toggleAttribute('hidden',paused);pause.title=action;pause.setAttribute('aria-label',action);
};
/* Transcrição */
const modelButtons=[...document.querySelectorAll('.modelo')];
const modelSizes={tiny:75,base:142,small:466};
const pickModel=button=>{const value=button.dataset.value;send('transcription-model:'+value)};
modelButtons.forEach(button=>button.onclick=()=>pickModel(button));
$('modelOptions').addEventListener('keydown',e=>stepFocus(modelButtons,e,pickModel));
['transcriptionBrowse','transcriptionChange','transcriptionRetry','transcriptionAnother'].forEach(id=>$(id).onclick=()=>send('choose-transcription-video'));
$('transcriptionModelAction').onclick=()=>send('download-whisper-model');
$('transcriptionStart').onclick=()=>send('start-transcription');
$('transcriptionCancel').onclick=()=>send('cancel-transcription');
$('transcriptionCopy').onclick=()=>send('copy-transcript');
$('transcriptionExport').onclick=()=>send('save-transcript-srt');
const calmStatus=/^(Modelo |Vídeo escolhido|Instale o modelo|O modelo opcional|Download cancelado|Transcrição cancelada|Escolha ou|Cancelando|Whisper terminou)/;
const transcriptTime=(value,hours)=>{const total=Math.max(0,Math.floor((Number(value)||0)/1000));return(hours?[Math.floor(total/3600),Math.floor(total%3600/60),total%60]:[Math.floor(total/60),total%60]).map(pad).join(':')};
let segmentsKey='',dragging=false,transcriptionState={};
const renderSegments=segments=>{
  const key=JSON.stringify(segments);
  if(key===segmentsKey)return;
  segmentsKey=key;
  const hours=segments.some(x=>x.startMs>=3600000);
)HTML"
LR"HTML(  $('transcriptSegments').replaceChildren(...segments.map(item=>{const row=make('p','trecho');if(hours)row.style.gridTemplateColumns='68px 1fr';row.append(make('time','',transcriptTime(item.startMs,hours)),make('span','',(item.text||'').trim()));return row}));
  $('transcriptOutput').querySelector('.rola').scrollTop=0;
};
const renderTranscription=t=>{
  transcriptionState=t;
  const segments=Array.isArray(t.segments)?t.segments:[],status=t.status||'',busy=Boolean(t.busy),ready=Boolean(t.modelReady),hasVideo=Boolean(t.videoPath);
  const problem=!busy&&status&&!calmStatus.test(status)?status:'',silent=!busy&&hasVideo&&status.startsWith('Whisper terminou'),done=!busy&&segments.length>0&&!dragging,dropping=!hasVideo&&!busy||dragging;
  const model=t.modelId||'base',readyModels=t.readyModels||[],button=modelButtons.find(x=>x.dataset.value===model)||modelButtons[1],modelName=button.firstChild.textContent;
  $('transcriptOutput').hidden=!done;$('transcriptionSetup').hidden=done;
  $('videoDrop').hidden=!dropping;$('videoCard').hidden=dropping;
  $('videoDrop').classList.toggle('sobre',dragging);
  const dropError=dropping&&!dragging?problem:'';
  $('dropIcon').hidden=Boolean(dropError);$('dropErrorIcon').hidden=!dropError;$('dropError').hidden=!dropError;$('dropTitle').hidden=Boolean(dropError);
  setText($('dropError'),dropError);setText($('dropTitle'),dragging?'Solte para escolher este vídeo':'Arraste seu vídeo para cá');$('transcriptionBrowse').hidden=dragging;
  setText($('transcriptionFileName'),t.videoName||'');$('transcriptionFileName').title=t.videoName||'';
  $('transcriptionChange').hidden=busy||silent;
  $('modelTitle').hidden=$('modelOptions').hidden=silent&&!dropping;
  modelButtons.forEach(x=>{const on=x===button,value=x.dataset.value;x.setAttribute('aria-checked',String(on));x.tabIndex=on?0:-1;x.disabled=busy;setText(x.lastElementChild,readyModels.includes(value)?'Baixado':'~'+modelSizes[value]+' MiB')});
  $('transcriptionSilent').hidden=!silent||dropping;
  $('transcriptionReady').hidden=busy||silent||dropping;
  $('transcriptionModelAction').hidden=ready;$('transcriptionStart').hidden=!ready;
  setText($('modelActionLabel'),'Baixar modelo · '+modelSizes[model]+' MiB');
  const note=$('transcriptionNote');setText(note,problem||(ready?'O modelo já está neste computador.':'O modelo é baixado uma vez só.'));note.classList.toggle('erro',Boolean(problem));
  $('transcriptionBusy').hidden=!busy;
  const progress=Math.max(0,Math.min(100,Math.round(Number(t.progress)||0))),stopping=status.startsWith('Cancelando');
  setText($('progressLabel'),stopping?'Cancelando…':ready?(status.startsWith('Lendo')?'Lendo o áudio do vídeo':'Transcrevendo o vídeo'):'Baixando o modelo '+modelName);
  setText($('progressValue'),progress+'%');$('transcriptionProgress').setAttribute('aria-valuenow',String(progress));$('transcriptionProgress').firstElementChild.style.width=progress+'%';
  setText($('progressNote'),ready?'Você pode continuar usando o computador.':Math.round(modelSizes[model]*progress/100)+' de '+modelSizes[model]+' MiB');
  $('transcriptionCancel').disabled=stopping;
  if(done){
    setText($('transcriptName'),t.videoName||'Transcrição');$('transcriptName').title=t.videoName||'';
    setText($('transcriptNote'),/^(Concluída|Modelo )/.test(status)?'Qualidade '+modelName.toLowerCase():status);$('transcriptNote').title=status;
  }
  renderSegments(segments);
};
/* Arrastar um vídeo: o caminho do arquivo só existe do lado nativo. */
let dragDepth=0;
const hasFiles=e=>[...(e.dataTransfer?.types||[])].includes('Files');
const canDrop=()=>activeTab==='transcription'&&!transcriptionState.busy;
const setDragging=on=>{if(dragging===on)return;dragging=on;renderTranscription(transcriptionState)};
document.addEventListener('dragenter',e=>{if(!hasFiles(e))return;e.preventDefault();dragDepth++;setDragging(canDrop())});
document.addEventListener('dragover',e=>{if(!hasFiles(e))return;e.preventDefault();e.dataTransfer.dropEffect=canDrop()?'copy':'none'});
document.addEventListener('dragleave',e=>{if(!hasFiles(e))return;dragDepth=Math.max(0,dragDepth-1);if(!dragDepth)setDragging(false)});
document.addEventListener('drop',e=>{if(!hasFiles(e))return;e.preventDefault();dragDepth=0;setDragging(false);if(canDrop())window.chrome?.webview?.postMessageWithAdditionalObjects?.('drop-video',e.dataTransfer.files)});

/* Escolha da janela */
const windowPicker=$('windowPicker'),pickerList=$('pickerList'),pickerSearch=$('pickerSearch'),pickerRecord=$('pickerRecord');
const behindPicker=[...$('app').children].filter(x=>x!==windowPicker);
let pickerItems=[],pickerVisible=[],pickerSelected='',pickerSwitching=false;
const closeWindowPicker=pick=>{
  if(windowPicker.hidden)return;
  if(pick&&pickerSwitching&&pickerItems.some(w=>w.id===pick&&w.current))pick='';
  windowPicker.hidden=true;behindPicker.forEach(x=>x.inert=false);
  (pickerSwitching?$('targetSwitch'):$('record')).focus();
  send(pick?'record-window:'+pick:'window-picker-cancel');
};
const selectPickerRow=(id,scroll)=>{
  pickerSelected=id;pickerSearch.removeAttribute('aria-activedescendant');
  [...pickerList.children].forEach(row=>{const on=row.dataset.id===id;row.setAttribute('aria-selected',String(on));row.querySelector('.meio').firstChild.classList.toggle('forte',on);if(on){pickerSearch.setAttribute('aria-activedescendant',row.id);if(scroll)row.scrollIntoView({block:'nearest'})}});
  pickerRecord.disabled=!id;
};
const pickerRow=(w,index)=>{
  const row=make('div','item');row.id='janela-'+index;row.dataset.id=w.id;row.title=w.title;row.setAttribute('role','option');
  let picture;
  if(w.icon){picture=make('img','prog');picture.src=w.icon;picture.alt=''}else{picture=make('span','prog inicial',(w.app||w.title||'?').trim().charAt(0).toUpperCase());picture.setAttribute('aria-hidden','true')}
  const middle=make('div','meio');middle.append(make('span','corta',w.title),make('span','peq corta',w.app||'Aplicativo'));
  row.append(picture,middle);
  if(w.current||w.minimized)row.append(make('span',w.current?'selo rec':'selo',w.current?'Gravando agora':'Minimizada'));
  row.onclick=()=>selectPickerRow(w.id,false);row.ondblclick=()=>closeWindowPicker(w.id);
  return row;
};
const renderPicker=()=>{
  const query=pickerSearch.value.trim().toLowerCase(),none=!pickerItems.length;
  pickerVisible=pickerItems.filter(w=>!query||(w.title+' '+w.app).toLowerCase().includes(query));
  pickerList.replaceChildren(...pickerVisible.map(pickerRow));
  $('pickerScroll').hidden=!pickerVisible.length;$('pickerEmpty').hidden=Boolean(pickerVisible.length);
  setText($('pickerEmptyText'),none?'Nenhuma janela aberta para gravar.':'Nenhuma janela encontrada.');$('pickerEmptyIcon').setAttribute('href',none?'#i-janela':'#i-busca');
  pickerSearch.disabled=none;$('pickerSearchBox').classList.toggle('off',none);
  selectPickerRow(pickerVisible.some(w=>w.id===pickerSelected)?pickerSelected:((pickerVisible.find(w=>!w.current)||pickerVisible[0])?.id||''),false);
};
const showWindowPicker=(items,options)=>{
  closeMenu();clearStartError();
  pickerItems=Array.isArray(items)?items:[];pickerSwitching=Boolean(options&&options.switching);pickerSelected='';pickerSearch.value='';
  setText($('pickerTitle'),pickerSwitching?'Trocar janela gravada':'Escolha a janela');setText(pickerRecord,pickerSwitching?'Gravar esta janela':'Gravar janela');
  setText($('pickerCount'),pickerItems.length===1?'1 janela aberta':pickerItems.length+' janelas abertas');
  renderPicker();windowPicker.hidden=false;behindPicker.forEach(x=>x.inert=true);$('pickerScroll').scrollTop=0;
  setTimeout(()=>(pickerItems.length?pickerSearch:$('pickerCancel')).focus(),30);
};
pickerSearch.addEventListener('input',renderPicker);
$('pickerClose').onclick=()=>closeWindowPicker('');
$('pickerCancel').onclick=()=>closeWindowPicker('');
pickerRecord.onclick=()=>pickerSelected&&closeWindowPicker(pickerSelected);
windowPicker.addEventListener('mousedown',e=>{if(e.target===windowPicker)closeWindowPicker('')});
document.addEventListener('keydown',e=>{
  if(windowPicker.hidden)return;
  if(e.key==='Escape'){e.preventDefault();closeWindowPicker('')}
  else if(e.key==='Enter'&&!e.target.closest('button')){e.preventDefault();if(pickerSelected)closeWindowPicker(pickerSelected)}
  else if(e.key==='ArrowDown'||e.key==='ArrowUp'){
    e.preventDefault();if(!pickerVisible.length)return;
    const index=pickerVisible.findIndex(w=>w.id===pickerSelected),next=e.key==='ArrowDown'?Math.min(pickerVisible.length-1,index+1):Math.max(0,index-1);
    selectPickerRow(pickerVisible[next].id,true);
  }
});

window.fastRecord={
  setState:s=>{$('pin').setAttribute('aria-pressed',String(Boolean(s.pinned)));renderDock(s);renderRecordings(s.recordings);renderSettings(s);renderTranscription(s.transcription||{})},
  showWindowPicker,showStartError,
};
send('ready');
</script>
</body>
</html>
)HTML";

} // namespace fastrecord::ui
