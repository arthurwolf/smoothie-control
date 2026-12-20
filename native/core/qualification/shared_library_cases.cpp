#include <smoothie_control/core.hpp>
#include <fstream>
#include <iostream>
#include <iterator>
#include <cmath>
#include <stdexcept>
using namespace smoothie_control;
namespace {
struct NetworkTextPort final : MeasurementPort {
 Result<TextMetrics> measure_text(const TextMeasureRequest& r) override {
  const double chars=std::max(1.0,std::floor(std::max(1.0,r.max_width-31.0)/8.0));
  const double lines=r.wrap&&*r.wrap=="char"?std::ceil(r.text.size()/chars):1;
  return Result<TextMetrics>::success({std::min(r.max_width,double(r.text.size())*8),16*lines,12,lines,16});
 }
 Result<AssetMetrics> measure_asset(const AssetReference&) override {return Result<AssetMetrics>::success({24,24});}
};
bool network_label_fits(const std::string& root,bool legacy){
 std::ifstream f(root+"/demos/3d-printer/wifi-networks.yaml",std::ios::binary);Bytes bytes{std::istreambuf_iterator<char>(f),{}};if(!f){std::cerr<<"missing demo network screen\n";return false;}
 if(legacy){std::string text(bytes.begin(),bytes.end());std::size_t pos=0;while((pos=text.find("height: 112, shrink: 0",pos))!=std::string::npos){text.replace(pos,22,"height: 32, shrink: 0");pos+=21;}pos=0;while((pos=text.find("wrap: \"char\"\n",pos))!=std::string::npos){const auto start=text.rfind('\n',pos);text.erase(start==std::string::npos?0:start+1,pos+13-(start==std::string::npos?0:start+1));pos=start==std::string::npos?0:start+1;}bytes=Bytes(text.begin(),text.end());}
 NetworkTextPort port;RuntimeConfig cfg;cfg.viewport.width=172;cfg.viewport.height=640;cfg.viewport.orientation=Viewport::Orientation::portrait;cfg.measurement_port=&port;
 std::ifstream theme_file(root+"/themes/light.yaml",std::ios::binary);Bytes theme_bytes{std::istreambuf_iterator<char>(theme_file),{}};auto theme=decode_theme(theme_bytes,cfg.limits);if(!theme.ok){std::cerr<<"theme "<<theme.error.message<<'\n';return false;}cfg.theme=theme.value;
 auto made=create_runtime(cfg);if(!made.ok){std::cerr<<"runtime "<<made.error.message<<'\n';return false;}auto& runtime=*made.value;
 auto started=runtime.dispatch(CoreEvent{1,CoreStart{"demo","wifi-networks.yaml"}});if(!started.ok)return false;
 const ReadContent* read=nullptr;for(const auto& e:started.value)if((read=std::get_if<ReadContent>(&e)))break;if(!read)return false;
 const auto key=read->key;const auto path=read->path;
 JsonValue::Array entries{JsonValue::Object{{"ssid","ABCDEFGHIJKLMNOPQRSTUVWXYZ123456"},{"rssi",-83.0},{"secure",true}}};
 auto network=runtime.dispatch(CoreEvent{2,HostRootChanged{"network",JsonValue::Object{{"scanning",false},{"networks",entries}}, {}}});if(!network.ok)return false;
 auto loaded=runtime.dispatch(CoreEvent{3,ContentLoaded{key,path,bytes}});if(!loaded.ok){std::cerr<<"load "<<loaded.error.message<<'\n';return false;}
 for(const auto& e:loaded.value)if(auto render=std::get_if<Render>(&e))for(const auto& n:render->frame().nodes)if(n.id=="network_slot_0"&&n.text){
  const auto per_line=std::max(1.0,std::floor((n.bounds.width-31.0)/8.0));
  std::cerr<<"Network row text="<<*n.text<<" width="<<n.bounds.width<<" height="<<n.bounds.height<<" wrap="<<n.text_wrap.value_or("absent")<<" required="<<16*std::ceil(n.text->size()/per_line)<<'\n';
  return n.text->find("ABCDEFGHIJKLMNOPQRSTUVWXYZ123456")!=std::string::npos&&n.text->find("-83 dBm *")!=std::string::npos&&n.text_wrap&&*n.text_wrap=="char"&&n.bounds.height>=16*std::ceil(n.text->size()/per_line);
 }
 std::cerr<<"Network row not present in rendered effects\n";return false;
}
}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 const std::string root=argv[1];int failures=0;unsigned decoded=0;
 for(const auto* name:{"wifi.yaml","wifi-networks.yaml","interfaces.yaml"}){
  const std::string path=root+"/examples/shared-screens/device-v1/responsive/"+name;
  std::ifstream input(path,std::ios::binary);Bytes bytes{std::istreambuf_iterator<char>(input),{}};
  auto result=decode_screen(bytes,Limits{});
  if(!input||!result.ok){++failures;std::cerr<<"Shared screen decode failed "<<name<<": "<<(result.ok?"missing input":result.error.code+": "+result.error.message)<<"\n";}else ++decoded;
 }
 if(network_label_fits(root,true)){++failures;std::cerr<<"Legacy clipped network row unexpectedly passed\n";}
 if(!network_label_fits(root,false)){++failures;std::cerr<<"Network name and signal do not fit on the narrow display\n";}
 std::cout<<"{\"type\":\"result\",\"shared_screens_decoded\":"<<decoded<<",\"failures\":"<<failures<<"}\n";return failures?1:0;
}
