#include "probe_measurement.hpp"
#include "probe_scan.hpp"
#include "probe_bore.hpp"
#include "probe_touch.hpp"
#include "probe_write.hpp"
#include "probe_path.hpp"
#include "probe_run.hpp"
#include "probe_catalogue.hpp"
#include <iostream>

int main(){
 unsigned passed=0;
 const auto check=[&](bool ok,const char* what){
  if(!ok){std::cerr<<"Probing regression failed: "<<what<<'\n';std::exit(1);}
  ++passed;
 };
 measurement_tests(check);
 scan_tests(check);
 bore_tests(check);
 touch_tests(check);
 write_tests(check);
 path_tests(check);
 run_probe_tests(check);
 probe_catalogue_test(check);
 std::cout<<"Probing geometry checks passed: "<<passed<<'\n';
}
