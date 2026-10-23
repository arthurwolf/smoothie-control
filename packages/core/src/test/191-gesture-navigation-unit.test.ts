import { expect, it } from 'bun:test';
import { GestureNavigation } from '../runtime/gesture_navigation';

it('keeps chronological previous separate from menu parent, ignoring utility screens',()=>{
 const navigation=new GestureNavigation('home.yaml');
 navigation.commit('home.yaml');navigation.commit('menu.yaml',{parent:'home.yaml'});navigation.commit('input.yaml',{parent:'menu.yaml'});
 expect(navigation.parent('input.yaml',1)).toBe('menu.yaml');
 navigation.commit('context.yaml',{utility:true});navigation.commit('input.yaml');
 expect(navigation.previous()).toBe('menu.yaml');
 navigation.commit('bookmark.yaml',{parent:'home.yaml'});
 expect(navigation.parent('bookmark.yaml',1)).toBe('home.yaml');
 expect(navigation.previous()).toBe('input.yaml');
 navigation.commit('input.yaml');expect(navigation.previous()).toBe('bookmark.yaml');
 navigation.commit('bookmark.yaml');expect(navigation.previous()).toBe('input.yaml');
});
it('detects cycles and never guesses parent from path directories',()=>{
 const navigation=new GestureNavigation('root.yaml');
 navigation.commit('unvisited/deep/file.yaml');
 expect(navigation.parent('unvisited/deep/file.yaml',1)).toBeUndefined();
 navigation.commit('a.yaml',{parent:'b.yaml'});navigation.commit('b.yaml',{parent:'a.yaml'});
 expect(navigation.parent('b.yaml',3)).toBeUndefined();
 expect(navigation.parent('b.yaml',0)).toBeUndefined();
});
it('clones transactionally and bounds remembered navigation edges',()=>{
 const navigation=new GestureNavigation('root.yaml',3);navigation.commit('root.yaml');navigation.commit('a.yaml');
 const copy=navigation.clone();copy.commit('b.yaml');
 expect(navigation.previous()).toBe('root.yaml');expect(copy.previous()).toBe('a.yaml');
 for(let index=0;index<10;index++)copy.commit(`${index}.yaml`);
 expect(copy.size()).toBeLessThanOrEqual(3);
});
