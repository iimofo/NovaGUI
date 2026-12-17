import { readdirSync, readFileSync } from 'node:fs'
import { join, relative } from 'node:path'

const root = '.vitepress/dist'
const origin = 'https://novagui.mustafahashim.com'
const files = new Set(readdirSync(root, {recursive:true, withFileTypes:true})
  .filter(entry=>entry.isFile())
  .map(entry=>relative(root,join(entry.parentPath,entry.name)).replaceAll('\\','/')))
const pages = [...files].filter(p=>p.endsWith('.html'))
for (const name of ['index.html','api/index.html','api/namespacetinygui.html','404.html'])
  if (!files.has(name)) throw Error('Missing '+name)
if (!readFileSync(join(root,'sitemap.xml'),'utf8').includes('<loc>'+origin+'/'))
  throw Error('Missing official sitemap URL')

let count = 0
for (const page of pages) {
  const html = readFileSync(join(root,page),'utf8')
  for (const [,href] of html.matchAll(/\b(?:href|src)="([^"]+)"/g)) {
    const url = new URL(href, origin+'/'+page)
    if (url.origin !== origin) continue
    let name = decodeURIComponent(url.pathname.slice(1))
    if (!name || name.endsWith('/')) name += 'index.html'
    if (!files.has(name) && !files.has(name+'.html')) throw Error(page+' missing '+href)
    count++
  }
}
console.log(pages.length+' pages, '+count+' local page and asset references checked')
