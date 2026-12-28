import {useEffect, useState} from 'react';

export const REPO = 'https://github.com/srviniaviz/fast-recorder';
const LATEST = `${REPO}/releases/latest`;

export type Release = {version: string; setup: string; zip: string; rpm: string; rpmName: string};

// Enquanto a consulta não responde, ou se ela falhar, os botões levam à página da versão.
const fallback: Release = {version: '', setup: LATEST, zip: LATEST, rpm: LATEST, rpmName: 'fast-record-*.rpm'};

type Asset = {name: string; browser_download_url: string};

export function useRelease() {
  const [release, setRelease] = useState(fallback);
  useEffect(() => {
    const abort = new AbortController();
    fetch('https://api.github.com/repos/srviniaviz/fast-recorder/releases/latest', {signal: abort.signal})
      .then(response => (response.ok ? response.json() : Promise.reject(response.status)))
      .then((data: {tag_name: string; assets: Asset[]}) => {
        const find = (ending: string) => data.assets.find(asset => asset.name.endsWith(ending));
        const rpm = find('.rpm');
        setRelease({
          version: data.tag_name.replace(/^v/, ''),
          setup: find('-Setup.exe')?.browser_download_url ?? LATEST,
          zip: find('.zip')?.browser_download_url ?? LATEST,
          rpm: rpm?.browser_download_url ?? LATEST,
          rpmName: rpm?.name ?? fallback.rpmName,
        });
      })
      .catch(() => {});
    return () => abort.abort();
  }, []);
  return release;
}
