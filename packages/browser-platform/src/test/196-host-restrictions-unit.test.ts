import { describe, expect, it } from 'bun:test';
import { restrict_capabilities } from '../composition/host_restrictions';

const capabilities = { home: true, jog: true, set_output: true, 'job.list': true, 'job.pause': true, 'query.status': true, stop: true };

describe('host restrictions on the published capabilities', () => {
 it('should withdraw every refused operation from a watching panel and keep its readings', () => {
  expect(restrict_capabilities(capabilities, ['refresh_status', 'query', 'job_list'])).toEqual({
   home: false, jog: false, set_output: false, 'job.list': true, 'job.pause': false, 'query.status': true, stop: true
  });
 });
 it('should never add a capability or re-enable one the profile lacks', () => {
  expect(restrict_capabilities({ jog: false }, ['jog', 'home'])).toEqual({ jog: false });
 });
 it('publishes console capability when typed unlock is granted', () => {
  expect(restrict_capabilities({ console: true }, ['unlock'])).toEqual({ console: true });
  expect(restrict_capabilities({ console: true }, [])).toEqual({ console: false });
 });
 it('should leave the profile it was given untouched', () => {
  const profile = { home: true };
  restrict_capabilities(profile, []);
  expect(profile).toEqual({ home: true });
 });
});
