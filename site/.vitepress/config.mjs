import { defineConfig } from 'vitepress'
const pages = [
  ['Install the SDK','install'], ['First window','quickstart'], ['Component gallery','gallery'],
  ['Framework guide','guide'], ['Accessibility & MCP','platform'], ['Performance','performance'],
  ['API reference','reference'], ['Architecture','generated/ARCHITECTURE'],
  ['Migration & troubleshooting','migration'], ['Changelog','generated/CHANGELOG'],
  ['Roadmap','generated/ROADMAP'], ['Downloads','download']
].map(([text,path])=>({text,link:'/'+path}))
export default defineConfig({
  title:'NovaGUI', description:'Independent C++20 immediate-mode GUI framework',
  base:'/', cleanUrls:true, appearance:true,
  sitemap:{hostname:'https://novagui.mustafahashim.com/'},
  themeConfig:{
    logo:'/mark.svg',
    nav:[pages[0],pages[2],pages[6],pages[11]],
    sidebar:[{text:'Develop · 2.0.0-beta.1',items:pages.slice(0,7)},
             {text:'Project',items:pages.slice(7)}],
    socialLinks:[{icon:'github',link:'https://github.com/iimofo/NovaGUI'}],
    search:{provider:'local'},footer:{message:'NovaGUI · MIT licensed · Local beta candidate'}
  }
})
