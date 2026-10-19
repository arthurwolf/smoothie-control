import {test, expect} from 'bun:test';

const source = await Bun.file(new URL('./viewer.js', import.meta.url)).text();
const helper_source = source.slice(source.indexOf('  const entity_kind ='), source.indexOf('  const machine_labels ='));
const element = (tag, attrs, ...children) => ({tag, attrs, children});
const helpers = new Function('el', 'types', `${helper_source}; return {entity_kind, entity_label, review_label, entity_counts, entity_badges, functional_label};`)(element, new Map([['navigation', {title:'Navigation'}]]));

test('retained records count references separately from candidates and other operational entities', () => {
  expect(helpers.entity_counts([{}, {entity_kind:'screen-state'}, {entity_kind:'physical-reference'}, {entity_kind:'led-state'}]))
    .toBe('4 retained records · 2 screen-state candidates · 1 physical references · 1 other operational entities');
});

test('unannotated entries remain candidates with legacy-unverified review badges', () => {
  expect(helpers.entity_label({})).toBe('Screen-state candidate');
  expect(helpers.review_label({})).toBe('Entity review: legacy-unverified');
  expect(JSON.stringify(helpers.entity_badges({}))).toContain('legacy-unverified');
});

test('reference cards expose review status and disavow historical functional classification', () => {
  const reference = {entity_kind:'physical-reference', entity_kind_review_status:'source-reviewed', type_id:'navigation'};
  expect(helpers.entity_label(reference)).toBe('Physical reference');
  expect(helpers.review_label(reference)).toBe('Entity review: source-reviewed');
  expect(helpers.functional_label(reference)).toBe('Historical functional type: inapplicable to physical reference');
  expect(helpers.functional_label({type_id:'navigation'})).toBe('Functional type: Navigation');
});

test('catalog retains references in a separate visible group and retains ungrouped operational records', () => {
  expect(source).toContain('!is_reference(s)&&s.category_id===category.id');
  expect(source).toContain('const references=filtered.filter(is_reference)');
  expect(source).toContain('references.map(screen_card)');
  expect(source).toContain('ungrouped.map(screen_card)');
  expect(source).not.toContain('recorded screens');
});

test('importance preserves build null exclusion reasons and marks reference type inapplicable', () => {
  expect(source).toContain("s.score==null?el('div',{class:'unscored'}");
  expect(source).toContain("s.unscored_reason||'No scenario estimate is available.'");
  expect(source).toContain("is_reference(screen)?'Historical type inapplicable'");
});
