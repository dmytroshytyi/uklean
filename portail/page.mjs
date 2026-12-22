// Author : Dmytro Shytyi , date 22:12:2026
import {reponse} from "./distribution.mjs";

export const declaration = "Я зобов’язуюся використовувати проєкт uklean, його код і результати "
  + "виключно в позитивних цілях. Я не використовуватиму їх для завдання шкоди людям, "
  + "порушення їхніх прав або пошкодження чужих систем.";

import {texte, notice} from "./confidentialite.mjs";
const etapes = ["GitHub", "LinkedIn", "Телефон", "Підпис", "Доступ"];
const marque = "<span>uklean <small>Автор — Dmytro Shytyi</small></span>";
export const style = `
*{box-sizing:border-box}body{margin:0;color:#141414;font:16px/1.5 system-ui,sans-serif}
main{width:min(100% - 36px,680px);margin:clamp(20px,7vh,68px) auto}
header,footer,.liens{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
header{padding-bottom:18px;border-bottom:2px solid;font:600 23px monospace;letter-spacing:-1px}
header a,footer,small{font:14px/1.55 system-ui,sans-serif;color:#555;letter-spacing:normal}
h1{font-size:clamp(27px,6vw,40px);line-height:1.13;letter-spacing:-.04em;margin:28px 0 12px}
h2{font-size:18px;margin:26px 0 8px}p{margin:12px 0 18px}a{color:inherit;text-underline-offset:3px}
ol{display:flex;padding:0;gap:5px;margin:32px 0 18px;list-style:none}
li{flex:1;border-top:3px solid #d5d5d5;font-size:clamp(11px,3vw,15px);padding-top:7px;color:#666}
li.fait,li[aria-current]{color:#111;border-color:#111}li[aria-current]{font-weight:750}
button,.action,input{font:inherit;padding:13px 16px;border:1px solid #111;border-radius:4px}
button,.action{display:block;background:#111;color:#fff;text-align:center;font-weight:600;cursor:pointer;text-decoration:none}
button:hover,.action:hover{background:#383838}.liens>*{flex:1;min-width:190px}
input:not([type=checkbox]){width:100%;margin:7px 0 18px}input[type=checkbox]{width:21px;height:21px;accent-color:#111;flex:none;margin:2px 0}
label{display:flex;gap:12px}p{overflow-wrap:anywhere}blockquote,pre,code{overflow-wrap:anywhere;white-space:pre-wrap}
blockquote,pre{margin:14px 0 22px;padding:18px 20px;background:#f4f4f4;border-left:3px solid #111}
pre,code{font:14px/1.6 monospace;user-select:all}form button{width:100%;margin:18px 0}
footer{border-top:1px solid #ddd;margin-top:32px;padding-top:16px}
footer button{padding:0;color:#333;background:white;text-decoration:underline;border:none;margin:0;font-weight:500}
footer button:hover{background:#eee}details{margin-top:20px}summary{cursor:pointer}
:focus-visible{outline:3px double;outline-offset:4px}
`;

function reseau(resultat) {
  const messages = {
    invalide: "Укажіть адресу особистого профілю у форматі https://www.linkedin.com/in/…",
    present: "Таке посилання є у вашому публічному профілі GitHub.",
    absent: "У вашому публічному профілі GitHub такого посилання не знайдено.",
    indisponible: "GitHub зараз не відповідає. Можна продовжити реєстрацію."
  };
  const profil = resultat?.profil;
  return `<details ${resultat ? "open" : ""}><summary>Звірити профіль LinkedIn (необов’язково)</summary>
    <p>Звіряємо лише з публічними посиланнями вашого облікового запису GitHub.
    Збіг не доводить, що профіль належить вам. Результат не впливає на доступ.</p>
    <form method="post" action="/comparer">
    <label for="profil">Посилання на LinkedIn</label>
    <input id="profil" type="url" name="profil" autocomplete="off" maxlength="1024" required
      placeholder="https://www.linkedin.com/in/…" value="${profil ? texte("https://www." + profil) : ""}">
    <button>Звірити з GitHub</button></form>
    ${resultat ? `<p role="status">${messages[resultat.etat]}</p>` : ""}
    ${profil ? `<form action="https://www.google.com/search" method="get" target="_blank" rel="noopener noreferrer">
    <input type="hidden" name="q" value="site:${texte(profil)}">
    <small>Лише після натискання кнопки Google отримає адресу профілю без додаткових параметрів. Пошук відкриється в новій вкладці.</small>
    <button>Знайти профіль у Google</button></form>` : ""}
    <small>uklean не зберігає посилання чи результат звірки.</small></details>`;
}

function contenu(etape, p, version, origine, acces, responsable) {
  switch (etape) {
  case 0:
    return `<h1>Завантажити uklean</h1>
    <p>Підтвердьте пошту в GitHub, увійдіть у LinkedIn, підтвердьте номер через Telegram і підпишіть декларацію. Ви одразу отримаєте доступ до клонування, ZIP-архіву та програми для Linux.</p>
    <p>За обробку даних відповідає ${texte(responsable)}. Для підпису збережемо логін GitHub, ім’я й час перевірок на строк сеансу.
    Пошта й телефон потрібні лише для перевірки. <a href="/confidentialite">Як обробляються дані та які у вас права</a></p>
    <form method="post" action="/entree/github"><button>Увійти через GitHub</button></form>
    <small>Використаємо ваш обліковий запис і підтверджену основну адресу.</small>
    <details><summary>Прочитати декларацію</summary><blockquote>${declaration}</blockquote></details>`;
  case 1:
    return `<h1>Увійдіть у LinkedIn</h1>
    <p>GitHub підтвердив пошту для <strong>@${texte(p.compte)}</strong>.</p>
    <p>Вхід у LinkedIn обов’язковий. Після перевірки збережемо лише час входу в LinkedIn.</p>
    <form method="post" action="/entree/linkedin"><button>Увійти через LinkedIn</button></form>`;
  case 2:
    return `<h1>Підтвердьте номер</h1>
    <p>Вхід у GitHub (@${texte(p.compte)}) та LinkedIn підтверджено.</p>
    <p>Дозвольте Telegram передати підтверджений номер телефону. Доступ до листування та право надсилати повідомлення не запитуються.</p>
    <form method="post" action="/entree/telegram"><button>Підтвердити через Telegram</button></form>
    ${reseau(p.comparaison)}`;
  case 3:
    return `<h1>Декларація про використання</h1>
    <p>@${texte(p.compte)} · Пошту, вхід у LinkedIn і номер телефону підтверджено.</p>
    <blockquote>${declaration}</blockquote>
    <p>Підпис стосується доступу через портал. Ліцензії проєкту й сторонніх компонентів залишаються чинними.</p>
    <form method="post" action="/signer">
    <input type="hidden" name="version" value="${version}">
    <label for="nom">Ім’я та прізвище для підпису</label>
    <input id="nom" name="nom" autocomplete="name" minlength="2" maxlength="120" required>
    <label><input type="checkbox" required name="accord" value="oui">Погоджуюся з декларацією і підписую її вказаним вище ім’ям.</label>
    <button>Підписати й отримати доступ</button></form>`;
  case 4:
    return `<h1>Доступ відкрито</h1>
    <p>Декларацію підписано. Доступ діє до ${new Date(acces.fin * 1000).toISOString().slice(11,16)} UTC. Вихід закриває доступ одразу.</p>
    <div class="liens"><a class="action" href="/uklean.zip">Завантажити ZIP</a>
    <a class="action" href="/uklean-linux-x86_64">Linux x86-64</a></div>
    <h2>Клонувати репозиторій</h2>
    <pre>git -c credential.helper= clone --recurse-submodules ${texte(origine.replace("https://","https://uklean@"))}/uklean.git</pre>
    <details><summary>Показати тимчасовий пароль Git</summary>
    <p>Вставте цей пароль, коли Git запитає його для користувача uklean. Тримайте пароль у таємниці.</p>
    <pre>${acces.mot}</pre></details>
    <p><a href="/declaration.txt">Зберегти свою декларацію</a></p>
    <p><small>Номер підписаної декларації<br><code>${acces.recu}</code></small></p>`;
  }
}

export function page(env, version, etape = 0, profil = {}, acces = {}) {
  const suivi = etapes.map((e, i) => `<li ${i === etape ? 'aria-current="step"' : i < etape ? 'class="fait"' : ""}>${e}</li>`);
  return reponse(`<!doctype html><html lang="uk"><meta charset="utf-8"><meta name="author" content="Dmytro Shytyi">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>uklean · ${etapes[etape]}</title><style>${style}</style>
  <main><header>${marque}<a href="https://github.com/dmytroshytyi/uklean">README на GitHub</a></header>
  <ol aria-label="Етапи реєстрації">${suivi.join("")}</ol>
  ${contenu(etape, profil, version, env.ORIGINE, acces, env.RESPONSABLE)}
  ${etape ? `<details><summary>Мої дані та видалення</summary>
  <p><a href="/mes-donnees.json">Завантажити мої дані (JSON)</a></p>
  <p>Вихід і видалення одразу стирають цей запис із робочої бази та закривають доступ. Спочатку збережіть потрібні копії.</p>
  <form method="post" action="/effacer"><button>Видалити мій запис і вийти</button></form></details>` : ""}
  <footer><a href="/confidentialite">Приватність і правова інформація</a> uklean · Доступ для читання ${etape ? '<form method="post" action="/sortir"><button>Вийти</button></form>' : ""}</footer>
  </main></html>`, 200, {"Content-Type": "text/html; charset=utf-8", "Referrer-Policy": "same-origin"});
}

export function confidentialite(env) {
  return reponse(`<!doctype html><html lang="uk"><meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>uklean · Приватність</title><style>${style}</style>
  <main><header>${marque}<a href="/">До реєстрації</a></header>${notice(env)}
  <footer><a href="/">До реєстрації</a></footer></main></html>`, 200,
  {"Content-Type": "text/html; charset=utf-8"});
}

export function erreur(message, statut) {
  return reponse(`<!doctype html><html lang="uk"><meta charset="utf-8"><meta name="author" content="Dmytro Shytyi">
    <meta name="viewport" content="width=device-width, initial-scale=1"><title>uklean</title>
    <style>${style}</style><main><header>${marque}</header><h1>Доступ не відкрито</h1>
    <p role="alert">${texte(message)}</p><a href="/">Повернутися до реєстрації</a><p><a href="/confidentialite">Приватність і звернення</a></p></main></html>`,
    statut, {"Content-Type": "text/html; charset=utf-8"});
}
