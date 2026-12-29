// Exact Instance type from frozen Bench, exact gate and test from isolated package source. No sockets.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Instance {
    pub id:String,
    pub machine:String,
    pub session:String,
    pub console:String,
    pub pid:u32,
    pub started_at:Option<String>,
    pub restarts:u32,
    pub exact:bool,
}

fn f01_realtime_opt_in(endpoint:&str, target:&Instance, family:&str, axes:&str,
                       outputs:u8, grbl:bool, requested:Option<&str>)->bool{
    fn loopback(value:&str,prefix:&str,suffix:&str)->bool{
        value.strip_prefix(prefix).and_then(|s|s.strip_suffix(suffix))
            .is_some_and(|p|!p.is_empty()&&p.len()<=5&&!p.starts_with('0')&&p.bytes().all(|b|b.is_ascii_digit())
                &&p.parse::<u16>().is_ok_and(|n|n>0))
    }
    requested==Some(endpoint) && loopback(endpoint,"http://127.0.0.1:","")
        && loopback(&target.console,"ws://127.0.0.1:","/command")
        && target.exact && target.pid>0 && target.restarts==0
        && target.started_at.as_ref().is_some_and(|v|!v.is_empty())
        && target.id=="board0" && target.machine=="generic_corexy_pen_plotter_400_item_5"
        && target.session=="live_generic_corexy_pen_plotter_400_item_5"
        && family=="plotter" && axes=="XYZ" && outputs==0 && !grbl
}

#[cfg(test)]
mod f01_realtime_identity_tests {
    use super::*;
    #[test]
    fn only_exact_private_plotter_identity() {
        let endpoint="http://127.0.0.1:48363";
        let target=Instance { id:"board0".into(), machine:"generic_corexy_pen_plotter_400_item_5".into(),
            session:"live_generic_corexy_pen_plotter_400_item_5".into(), console:"ws://127.0.0.1:20352/command".into(),
            pid:123, started_at:Some("test-incarnation".into()), restarts:0, exact:true };
        let test=|target:&Instance| f01_realtime_opt_in(endpoint,target,"plotter","XYZ",0,false,Some(endpoint));
        assert!(test(&target));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",0,false,None));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",0,false,Some("http://127.0.0.1:48364")));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZA",0,false,Some(endpoint)));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",1,false,Some(endpoint)));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",0,true,Some(endpoint)));
        for mutate in 0..8 {
            let mut wrong=target.clone();
            match mutate {
                0=>wrong.exact=false, 1=>wrong.pid=0, 2=>wrong.restarts=1,
                3=>wrong.started_at=None, 4=>wrong.id="board1".into(), 5=>wrong.machine="other".into(),
                6=>wrong.session="wrong".into(), _=>wrong.console="ws://example.net:1234/command".into()
            }
            assert!(!test(&wrong));
        }
    }
}
