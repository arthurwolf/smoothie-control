use alloc::{collections::BTreeSet,string::String,vec::Vec};
use serde_json::Value;
use crate::client::Error;
struct Reader<'a>{bytes:&'a [u8],at:usize,nodes:usize}
impl Reader<'_>{
 fn ws(&mut self){while self.at<self.bytes.len()&&matches!(self.bytes[self.at],b' '|b'\r'|b'\n'|b'\t'){self.at+=1;}}
 fn take(&mut self,c:u8)->bool{self.ws();if self.bytes.get(self.at)==Some(&c){self.at+=1;true}else{false}}
 fn string(&mut self)->Result<String,Error>{
  if !self.take(b'"'){return Err(Error::Invalid);}let begin=self.at-1;
  while let Some(&c)=self.bytes.get(self.at){self.at+=1;if c==b'"'{return serde_json::from_slice::<String>(&self.bytes[begin..self.at]).map_err(|_|Error::Invalid);}if c<32{return Err(Error::Invalid);}if c==b'\\'{self.at+=1;}}
  Err(Error::Invalid)
 }
 fn value(&mut self,depth:usize)->Result<(),Error>{
  self.ws();self.nodes+=1;if depth>crate::abi::MAX_DEPTH||self.nodes>crate::abi::MAX_JSON{return Err(Error::Exhausted);}let c=*self.bytes.get(self.at).ok_or(Error::Invalid)?;
  if c==b'"'{self.string()?;return Ok(());}
  if c==b'{'||c==b'['{
   self.at+=1;let close=if c==b'{'{b'}'}else{b']'};if self.take(close){return Ok(());}let mut keys=BTreeSet::new();
   loop {if c==b'{'{let key=self.string()?;if keys.len()>=256||!keys.insert(key)||!self.take(b':'){return Err(Error::Invalid);}}self.value(depth+1)?;if self.take(close){return Ok(());}if !self.take(b','){return Err(Error::Invalid);}}
  }
  let begin=self.at;while let Some(c)=self.bytes.get(self.at){if matches!(*c,b','|b'}'|b']'|b' '|b'\r'|b'\n'|b'\t'){break;}self.at+=1;}
  if self.at==begin{return Err(Error::Invalid);}let value:Value=serde_json::from_slice(&self.bytes[begin..self.at]).map_err(|_|Error::Invalid)?;
  if let Value::Number(number)=value {let n=number.as_f64().ok_or(Error::Invalid)?;if !n.is_finite()||(n>9007199254740991.0||n< -9007199254740991.0){return Err(Error::Invalid);}}
  Ok(())
 }
}
pub(crate) fn decode(bytes:&[u8])->Result<Value,Error>{
 if bytes.is_empty()||bytes.len()>crate::abi::MAX_JSON||core::str::from_utf8(bytes).is_err(){return Err(Error::Invalid);}let mut reader=Reader{bytes,at:0,nodes:0};reader.value(0)?;reader.ws();if reader.at!=bytes.len(){return Err(Error::Invalid);}serde_json::from_slice(bytes).map_err(|_|Error::Invalid)
}
pub(crate) fn encode(value:&Value)->Result<Vec<u8>,Error>{
 // Value's Display streams fragments; reject before an application value can allocate an unbounded wire copy.
 struct Bounded(Vec<u8>);
 impl core::fmt::Write for Bounded{fn write_str(&mut self,text:&str)->core::fmt::Result{if text.len()>crate::abi::MAX_JSON-self.0.len(){return Err(core::fmt::Error);}self.0.extend_from_slice(text.as_bytes());Ok(())}}
 use core::fmt::Write;
 let mut output=Bounded(Vec::new());output.write_fmt(format_args!("{}",value)).map_err(|_|Error::Exhausted)?;decode(&output.0)?;Ok(output.0)
}
