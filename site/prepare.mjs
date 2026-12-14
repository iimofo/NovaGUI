import { mkdirSync, copyFileSync, readFileSync, writeFileSync } from 'node:fs'
import { execFileSync } from 'node:child_process'
mkdirSync('public/api', {recursive:true})
mkdirSync('generated', {recursive:true})
execFileSync('doxygen', ['Doxyfile'], {cwd:'..', stdio:'inherit'})
for (const page of ['CHANGELOG','ROADMAP','ARCHITECTURE']) {
  const contents = readFileSync('../'+page+'.md','utf8')
    .replace(/\]\((?!https?:|#)([^)]+)\)/g, '](https://github.com/iimofo/NovaGUI/blob/development/v2/$1)')
  writeFileSync('generated/'+page+'.md', contents)
}
for (const name of ['controls','table','charts','fields','dark','rtl'])
  copyFileSync('../docs/phase5/gallery-'+name+'.png', 'generated/'+name+'.png')
for (const name of ['minimal','counter'])
  copyFileSync('../examples/consumer/'+name+'.cpp', 'generated/'+name+'.cpp')
copyFileSync('../docs/phase5/gallery-dark.png', 'public/dark.png')
