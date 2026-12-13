import { describe, expect, it } from 'bun:test';
import { drop_shadow, node_clip_path } from '../render/scene_renderer';

describe('theme drop shadows in the browser renderer', () => {
 it('should write each shadow as a CSS box-shadow with zero defaults', () => {
  expect(drop_shadow(undefined)).toBe('');
  expect(drop_shadow([])).toBe('');
  expect(drop_shadow([{ y: 3, blur: 1, spread: -2, color: '#00000033' }, { x: 1, y: 2, blur: 2, color: '#00000024' }]))
   .toBe('0px 3px 1px -2px #00000033,1px 2px 2px 0px #00000024');
 });
 it('should keep the inset clip for nodes without a shadow', () => {
  const bounds = { x: 10, y: 10, width: 100, height: 40 };
  expect(node_clip_path({ bounds, clip: bounds })).toBe('inset(0px 0px 0px 0px)');
  expect(node_clip_path({ bounds, clip: { x: 10, y: 20, width: 80, height: 30 } })).toBe('inset(10px 20px 0px 0px)');
 });
 it('should widen the clip to the shadow area, relative to the node box', () => {
  const bounds = { x: 10, y: 10, width: 100, height: 40 };
  const shadow_clip = { x: 5, y: 8, width: 110, height: 50 };
  expect(node_clip_path({ bounds, clip: bounds, shadow_clip })).toBe('polygon(-5px -2px, 105px -2px, 105px 48px, -5px 48px)');
 });
});
