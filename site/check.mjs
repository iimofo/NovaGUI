import { existsSync, readdirSync, readFileSync } from 'node:fs'
import { join } from 'node:path'
const root = '.vitepress/dist'
const pages = readdirSync(root, {recursive:true})
  .filter(p=>p.endsWith('.html') && !p.startsWith('api') && !p.startsWith('assets'))
let count = 0
for (const page of pages) {
  const html = readFileSync(join(root,page),'utf8')
  for (const [,href] of html.matchAll(/(?:href|src)="([^"]+)"/g)) {
    if (/^(?:https?:|data:|#|mailto:|\/\/)/.test(href)) continue
    const url = new URL(href, 'https://localhost/NovaGUI/'+page.replaceAll('\\','/'))
    if (!url.pathname.startsWith('/NovaGUI/')) throw Error(page+' incorrect base '+href)
    let name = decodeURIComponent(url.pathname.slice(9))
    if (!name || name.endsWith('/')) name += 'index.html'
    const path = join(root,name)
    if (!existsSync(path) && !existsSync(path+'.html')) throw Error(page+' missing '+href)
    count++
  }
}
if (!existsSync(join(root,'api/namespacetinygui.html'))) throw Error('Missing tinygui namespace')
console.log(pages.length+' pages, '+count+' local page and asset references checked')
