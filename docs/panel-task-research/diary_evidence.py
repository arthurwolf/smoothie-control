"""Validate the bounded industrial diary record without deriving model parameters."""
import re


def validate_diary_evidence(data):
    columns=data['facility_columns']
    denominators=data['denominators']
    operators=data['operators_by_facility']
    measurements=denominators['measurements_by_facility']
    if not columns or len(set(columns))!=len(columns):
        raise ValueError('Diary facilities must be unique and nonempty')
    for counts,total in [(operators,denominators['operators']),
                         (measurements,denominators['measurements_total'])]:
        if (len(counts)!=len(columns) or type(total) is not int or
                any(type(value) is not int or value<=0 for value in counts) or sum(counts)!=total):
            raise ValueError('Diary operator and measurement denominators must conserve separately')
    for values in data['weekly_work_time_percent'].values():
        if len(values)!=len(columns):
            raise ValueError('Each diary task must retain every facility column')
        for value in values:
            if not isinstance(value,str):
                raise ValueError('Diary percentages retain source strings, including censoring')
            match=re.fullmatch(r'(<1|\d+) (?:\((<1|\d+)–(<1|\d+)\))',value)
            if match is None:
                match=re.fullmatch(r'(<1|\d+)',value)
            if match is None:
                raise ValueError('Invalid diary source percentage or range')
            groups=[part for part in match.groups() if part is not None]
            if any(part!='<1' and not 0<=int(part)<=100 for part in groups):
                raise ValueError('Diary percentages must lie between zero and100')
            if len(groups)==3:
                low,high=groups[1:]
                if (low!='<1' and high=='<1') or (low!='<1' and high!='<1' and int(low)>int(high)):
                    raise ValueError('Daily individual range is inverted')
    if not data['weekly_work_time_percent']:
        raise ValueError('Diary task table cannot be empty')
