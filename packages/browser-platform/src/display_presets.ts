import type {RoundLayout} from '@smoothie-control/contracts';
export interface DisplayPreset { readonly round_layout?:RoundLayout;readonly id:string;readonly label:string;readonly width:number;readonly height:number;readonly shape:'rect'|'round';readonly group:string; }
export const DISPLAY_PRESETS:readonly DisplayPreset[]=[
 {id:'esp-round',label:'ESP32 round',width:360,height:360,shape:'round',group:'Physical panels'},
 {id:'esp-square',label:'ESP32 square',width:360,height:360,shape:'rect',group:'Physical panels'},
 {id:'panel-480',label:'Square panel',width:480,height:480,shape:'rect',group:'Physical panels'},
 {id:'panel-landscape',label:'Landscape panel',width:800,height:480,shape:'rect',group:'Physical panels'},
 {id:'panel-portrait',label:'Portrait panel',width:480,height:800,shape:'rect',group:'Physical panels'},
 {id:'long-bar-portrait',label:'Long bar portrait',width:172,height:640,shape:'rect',group:'Physical panels'},
 {id:'long-bar-landscape',label:'Long bar landscape',width:640,height:172,shape:'rect',group:'Physical panels'},
 {id:'small-panel',label:'Small AMOLED',width:600,height:450,shape:'rect',group:'Physical panels'},
 {id:'pi-touch',label:'Pi touch display',width:1024,height:600,shape:'rect',group:'Physical panels'},
 {id:'144p',label:'144p compact',width:256,height:144,shape:'rect',group:'Standard displays'},
 {id:'vga',label:'VGA',width:640,height:480,shape:'rect',group:'Standard displays'},
 {id:'720p',label:'720p HD',width:1280,height:720,shape:'rect',group:'Standard displays'},
 {id:'1080p',label:'1080p Full HD',width:1920,height:1080,shape:'rect',group:'Standard displays'},
 {id:'1440p',label:'1440p QHD',width:2560,height:1440,shape:'rect',group:'Standard displays'},
 {id:'4k',label:'4K UHD',width:3840,height:2160,shape:'rect',group:'Standard displays'},
 {id:'square-720',label:'Square 720',width:720,height:720,shape:'rect',group:'Special formats'},
 {id:'square-1080',label:'Square 1080',width:1080,height:1080,shape:'rect',group:'Special formats'},
 {id:'wide',label:'Wide console',width:1920,height:720,shape:'rect',group:'Special formats'},
 {id:'ultrawide',label:'Ultrawide',width:3440,height:1440,shape:'rect',group:'Special formats'},
 {id:'portrait-hd',label:'Portrait HD',width:720,height:1280,shape:'rect',group:'Special formats'},
];
export const DEFAULT_DISPLAY=DISPLAY_PRESETS.find(preset=>preset.id==='esp-round')!;
