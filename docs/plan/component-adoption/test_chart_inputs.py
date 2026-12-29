"""Verify chart evidence paths without conflating canvas coordinates and samples."""
import unittest

from chart_inputs import inspect_layout


class ChartInputs(unittest.TestCase):
    def test_internet_gate_and_live_status_are_separate_inputs(self):
        layout = dict(root=dict(kind='empty_state', id='iss_empty_row',
                                visible_when='network.internet != "online" && live.status != "ok"'))
        self.assertEqual(inspect_layout(layout)['inputs'], [
            dict(path='/root/visible_when', node='iss_empty_row',
                 reads=['live.status', 'network.internet']),
        ])

    def test_numeric_lists_remain_attached_to_their_original_paths(self):
        layout = dict(root=dict(kind='container', children=[
            dict(kind='canvas', id='map', view_box=[0,0,320,240]),
            dict(kind='bar_chart', id='bars', values=[-1.5,0,2]),
            dict(kind='histogram', id='distribution', counts=[0,1,1,0]),
        ]))
        record = inspect_layout(layout)
        self.assertEqual([(a['path'], a['count']) for a in record['arrays']], [
            ('/root/children/0/view_box',4),
            ('/root/children/1/values',3),
            ('/root/children/2/counts',4),
        ])

    def test_indirect_updates_keep_the_owning_control(self):
        action = dict(kind='set_state', scope='screen', key='samples',
                      value=dict(expr='live.measurements'))
        record = inspect_layout(dict(root=dict(kind='button', id='read', events=dict(activate=[action]))))
        self.assertEqual(record['inputs'], [
            dict(path='/root/events/activate/0', node='read', action=action),
            dict(path='/root/events/activate/0/value/expr', node='read', reads=['live.measurements']),
        ])

    def test_each_chart_channel_keeps_its_own_source(self):
        layout = dict(root=dict(kind='container', children=[
            dict(kind='line_chart', id='history', series_key='one', series_key_2='two', series_key_3='three'),
            dict(kind='temperature_graph', id='heater', target_series_key='setpoints')
        ]))
        self.assertEqual(inspect_layout(layout)['inputs'], [
            dict(path='/root/children/0/series_key', node='history', series='one'),
            dict(path='/root/children/0/series_key_2', node='history', series='two'),
            dict(path='/root/children/0/series_key_3', node='history', series='three'),
            dict(path='/root/children/1/target_series_key', node='heater', series='setpoints'),
        ])

    def test_empty_series_and_missing_readings_stay_distinct(self):
        record = inspect_layout(dict(root=dict(kind='bar_chart', id='bars', series_key='samples'),
                                     state_defaults=dict(samples=[], values=[None,0], flags=[True,False])))
        self.assertEqual(record['arrays'], [])
        self.assertEqual(record['inputs'][0]['series'], 'samples')
        self.assertEqual(record['inputs'][1:], [
            dict(path='/state_defaults/samples', node=None, length=0, missing=[]),
            dict(path='/state_defaults/values', node=None, length=2, missing=[0]),
        ])
