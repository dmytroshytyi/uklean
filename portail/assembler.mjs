// Author : Dmytro Shytyi , date 22:12:2026
// Construction hors ligne. Cette liste exclut les configurations locales.
import {readFileSync,writeFileSync} from "node:fs";
import {gzipSync} from "node:zlib";
const chemins = [
  "LICENSE","NOTICE","README.md","README.uk.md","README.en.md",
  "docs/activation.md","docs/confidentialite.md",
  "tests/activation.mjs","tests/portail.mjs","tests/portail-notice.mjs",
  "portail/activation.mjs","portail/activation.html","portail/schema.sql",
  "portail/confidentialite.mjs","portail/distribution.mjs","portail/identite.mjs","portail/linkedin.mjs",
  "portail/origine.mjs","portail/page.mjs","portail/serveur.mjs","portail/vitrine.mjs","portail/worker.mjs"
];
const fichiers = Object.fromEntries(chemins.map(nom=>[nom,readFileSync(new URL("../"+nom,import.meta.url),"utf8")]));
const paquet = gzipSync(JSON.stringify(fichiers),{level:9}).toString("base64");
const lanceur = `// Author : Dmytro Shytyi , date 22:12:2026
// uklean | Apache-2.0 | Afficher les licences avec --license.
// Distribution autonome du portail, assemblée avec portail/assembler.mjs.
import {mkdirSync,mkdtempSync,rmSync,writeFileSync} from "node:fs";
import {dirname,join} from "node:path";
import {tmpdir} from "node:os";
import {pathToFileURL} from "node:url";
import {gunzipSync} from "node:zlib";
if (process.platform !== "linux" || typeof import.meta.main!=="boolean") {
  console.error("Linux et Node.js avec import.meta.main sont requis (22.18+ dans la branche 22 ou 24.2+).");
  process.exit(1);
}
process.umask(0o077);
const dossier=mkdtempSync(join(tmpdir(),"uklean-portail-"));
process.on("exit",()=>rmSync(dossier,{recursive:true,force:true}));
try {
  const contenu=JSON.parse(gunzipSync(Buffer.from("${paquet}","base64")).toString("utf8"));
  for (const [nom,data] of Object.entries(contenu)) {
    const fichier=join(dossier,nom);
    mkdirSync(dirname(fichier),{recursive:true});
    writeFileSync(fichier,data,{flag:"wx",mode:0o600});
  }
  const {main}=await import(pathToFileURL(join(dossier,"portail/activation.mjs")));
  await main(process.argv.slice(2));
} catch(e) {
  console.error("Échec du portail.",e.code||"Consulter --guide.");
  process.exitCode=1;
}
`;
writeFileSync(process.argv[2]||"uklean-access.mjs",lanceur,{flag:"wx",mode:0o644});
