"""Published rounded percentages must not become invented respondent counts."""
import copy
import unittest
import completion_audit


class PublishedPercentageTests(unittest.TestCase):
    def fixture(self):
        return {'title':'Company use <survey>', 'basis':'Subset denominator unknown',
                'denominator':'Respondents reporting company use, not operators',
                'limits':'Rounded source percentages; not profile weights',
                'groups':[{'label':label,'percentage':value} for label,value in
                          [('Daily',46),('Weekly',34),('Monthly',14),('Irregular',4),('Unknown',3)]]}

    def test_keeps_rounded_source_values_without_counts_or_normalization(self):
        function=getattr(completion_audit,'render_reported_percentage_finding',None)
        self.assertTrue(callable(function),'Missing published-percentage renderer')
        finding=self.fixture(); original=copy.deepcopy(finding)
        rendered=function(finding)
        self.assertIn('<td>46%</td>',rendered)
        self.assertIn('<td>3%</td>',rendered)
        self.assertNotIn('45.5%',rendered)
        self.assertIn('Company use &lt;survey&gt;',rendered)
        self.assertIn('not operators',rendered)
        self.assertNotIn('<th>Respondents</th>',rendered)
        self.assertEqual(finding,original)

    def test_rejects_invalid_or_incoherent_percentages(self):
        function=getattr(completion_audit,'render_reported_percentage_finding',None)
        self.assertTrue(callable(function),'Missing published-percentage renderer')
        for value in [float('nan'),float('inf'),-1,101,True,'46']:
            with self.subTest(value=value):
                finding=self.fixture();finding['groups'][0]['percentage']=value
                with self.assertRaises(ValueError):function(finding)
        for groups in [[],[{'label':'Only','percentage':10}]]:
            finding=self.fixture();finding['groups']=groups
            with self.assertRaises(ValueError):function(finding)

    def test_keeps_missing_denominator_explicit(self):
        function=getattr(completion_audit,'render_reported_percentage_finding',None)
        self.assertTrue(callable(function),'Missing published-percentage renderer')
        finding=self.fixture();finding['denominator']=''
        with self.assertRaises(ValueError):function(finding)
