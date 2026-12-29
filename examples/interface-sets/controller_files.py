# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""A controller file is reviewed locally before selection. Only Job Review can start it."""

IDENTITY = 'concat(text(machine.session_id ?? -1), ":", text(machine.connection_epoch ?? 0))'

ORDER = '(screen.file_order ?? "Card")'

HISTORY = f'(screen.history_connection ?? "") == {IDENTITY} ? (screen.recent_files ?? "") : ""'

def bind_file_rows(entries, recent, width, height):
    """Use the same projection for labels, scroll extent and the empty state."""
    rows = f'file_rows(machine.job_listing.entries, {ORDER}, {width}, {HISTORY})'
    count = f'(len({rows}) ?? 0)'
    entries['bindings'].update(items=rows, height=f'{count} * {height}')
    recent['visible_when'] = f'{ORDER} == "Recent" && {count} == 0'


def controller_files(node, text, button, nav, req, input_field, idle):
    listed = '(len(machine.job_listing.items) ?? 0) > 0'
    selectable = '(at(machine.capabilities, "job.select") ?? false)'
    playable = '(at(machine.capabilities, "job.start") ?? false)'
    selection = '(screen.job_select_delivery ?? "")'
    confirmed = f'({selection} == "" || {selection} == "acknowledged")'
    failure = (f'{selection} == "denied" ? "File selection denied" : '
               f'{selection} == "rejected" ? "Controller refused file" : '
               f'{selection} == "unreadable" ? "Unreadable selection reply" : '
               f'{selection} == "timeout" ? "Selection timed out · check controller" : '
               f'{selection} == "not_sent" ? "Selection not sent" : '
               f'{selection} == "uncertain" ? "Selection uncertain · check controller" : ')
    selecting = '(screen.job_select_delivery ?? "") == "pending"'
    available = f'({idle}) && !({selecting})'
    current = 'machine.job.state == "selected" && (machine.job.path ?? "") != ""'
    identity = IDENTITY

    def write(key, expr, scope='screen'):
        return {'kind':'set_state','scope':scope,'key':key,'value':{'expr':expr}}

    def row(children, **props):
        return node('container', children=children, layout={'direction':'row','gap':4,'shrink':0}, **props)

    def message(label, expr, when):
        result = text(label, expr)
        result.update(visible_when=when, wrap='char')
        return result

    def select_request(path):
        return {'kind':'machine_request','intent':{'kind':'job_select','path':{'expr':path}}}

    path = 'screen.draft_controller_files'
    directory = f'(at(machine.job_listing.folders, {path}) ?? false)'
    order = ORDER
    history = HISTORY
    viewed = '(screen.more_path ?? "") != ""'
    valid_more = f'{viewed} && (at(machine.job_listing.selectable, screen.more_path) ?? false) && screen.more_connection == {identity}'
    actions = [
        {**write('recent_files',f'file_history({history}, {path})'),'if':f'!{directory}'},
        {**write('history_connection',identity),'if':f'!{directory}'},
        write('more_path',f'{directory} ? "" : {path}'),
        write('more_connection',identity),
        {**write('folder_path',path),'if':directory},
        {'kind':'machine_request','if':directory,'intent':{'kind':'job_list','path':{'expr':path}}}]
    table = node('list',id='controller_files',window_size=4096,
                 extensions={'smoothie-control:equal-rows':True},
                 layout={'height':0,'shrink':0},
                 style={'text_role':'body','foreground':'foreground','background':'surface','radius':6},
                 a11y={'label':'Review file or open folder'},
                 bindings={'selected_key':'screen.more_path ?? ""'},
                 visible_when=listed, events={'change':actions,'submit':actions})
    choose = button('Select file',[write('job_path','screen.more_path','session'),select_request('screen.more_path')],
                    f'{available} && {selectable} && ({valid_more})')
    choose.update(id='file_choose',visible_when=f'!(({current}) && machine.job.path == screen.more_path && {confirmed})')
    dismiss = button('Back to files',[write('more_path','""')])
    dismiss['id']='file_dismiss'
    folder = '(machine.job_listing.folder ?? "") != "" ? machine.job_listing.folder : (screen.folder_path ?? "/sd")'
    refresh = req('Refresh','job_list',path={'expr':folder})
    refresh['events']['activate'][:0]=[write('more_path','""'),write('file_order','"Card"'),write('enter_path','false')]
    refresh.setdefault('a11y', {})['label'] = 'Refresh files'
    listing = '(screen.job_list_delivery ?? "")'
    refresh['enabled_when'] = f'({refresh["enabled_when"]}) && {listing} != "pending"'
    can_list = '(at(machine.capabilities, "job.list") ?? false)'
    manual = button('Find',[write('enter_path','!(screen.enter_path ?? false)')])
    manual['bindings']={'text':'(screen.enter_path ?? false) ? "Close" : "Find"'}
    manual.update(visible_when=f'{selectable} || {can_list}',id='file_find')
    for action in (refresh,manual):
        action['layout'].update(grow=1,basis=0,min_width=0)
    sort = button('Sort',[write('file_order',f'{order} == "Card" ? "Name" : {order} == "Name" ? "Size" : {order} == "Size" ? "Recent" : "Card"')])
    sort['events']['activate'].extend([write('more_path','""'),write('enter_path','false')])
    sort.update(id='file_sort',bindings={'text':f'{order} == "Card" ? "Sort" : {order}'})
    sort['layout'].update(grow=1,basis=0,min_width=0)
    tools = row([refresh,manual,sort],id='job-list-actions')
    entry = input_field('job_path','Controller file path')
    entry['bindings']['value']='screen.manual_path ?? ""'
    entry['events']['change'][0].update(scope='screen',key='manual_path')
    entry['events']['change'].append(write('path_connection',identity))
    # Completion copies only the reviewed full key, never the last selection request.
    complete=button('Use reviewed path',[write('manual_path','screen.more_path'),
                                         write('path_connection',identity)],valid_more)
    complete.update(id='file_complete',visible_when=valid_more)
    manual_select=button('Select entered path',[write('job_path','screen.manual_path','session'),select_request('screen.manual_path')],
                         f'(screen.manual_path ?? "") != "" && screen.path_connection == {identity} && {available} && {selectable}')
    prefix=input_field('file_prefix','Filename starts with')
    prefix.update(max_length=120,bindings={'value':'screen.file_prefix ?? ""'})
    prefix['events']['change'][0].update(scope='screen')
    find=req('Find in folder','job_list',path={'expr':folder},prefix={'expr':'screen.file_prefix ?? ""'})
    find.update(id='file_search',enabled_when=f'({find["enabled_when"]}) && {listing} != "pending" && (screen.file_prefix ?? "") != ""')
    find['events']['activate'].insert(0,write('enter_path','false'))
    find['events']['activate'].insert(0,write('more_path','""'))
    find['events']['activate'].insert(0,write('file_order','"Card"'))
    search_form=node('container',children=[text('Filename starts with'),prefix,find],
                     layout={'gap':4,'shrink':0},visible_when=can_list)
    path_form=node('container',children=[text('Exact path'),entry,complete,manual_select],
                   layout={'gap':4,'shrink':0},visible_when=selectable)
    manual_form=node('container',children=[search_form,path_form],layout={'gap':4,'shrink':0},
                     visible_when='screen.enter_path ?? false')
    review=nav('Review selected job','job-review')
    review['events']['activate'][0]['arguments']={'return_to':'file_list'}
    review.update(enabled_when=f'({current}) && {confirmed} && (!({viewed}) || (machine.job.path == screen.more_path && ({valid_more})))',visible_when=current,text='Review')
    review['layout'].update(grow=1,basis=0,min_width=0)
    review['id']='file_review'
    active=nav('Current job','job')
    active.update(id='file_active',visible_when=f'!({idle})')
    inspect=message('Files',f'({selecting}) ? "Selecting file…" : {failure}({current}) ? concat("Selected · ", machine.job.path) : '
                    f'concat({folder}, " · ", text(machine.job_listing.count ?? 0))',
                    f'({listed}) || ({selecting}) || ({current}) || !{confirmed}')
    inspect['id']='file_path_line'
    inspect['style']['text_role']='caption'
    empty=message('No files',
                  f'{listing} == "pending" ? "Checking folder…" : {listing} == "denied" ? "File listing denied" : '
                  f'{listing} == "timeout" ? "File listing timed out" : {listing} == "unreadable" ? "Cannot read folder" : '
                  f'!{selectable} && !{can_list} ? "File commands unavailable on this connection." : !{can_list} ? "Enter the controller path" : '
                  '(machine.job_listing.complete ?? false) == true ? "No files in this folder" : "No file list · refresh to load"',f'(machine.job_listing.count ?? 0) == 0')
    filtered=message('Search results','concat("Starts with · ", machine.job_listing.prefix ?? "", " · ", text(machine.job_listing.count ?? 0), " matches")',
                     '(machine.job_listing.prefix ?? "") != ""')
    empty['visible_when'] += ' && (machine.job_listing.prefix ?? "") == ""'
    partial=message('Partial file list.',None,f'(({listed}) || (machine.job_listing.prefix ?? "") != "") && machine.job_listing.complete != true')
    reason=message('Browse only',f'!{selectable} ? "Read only" : !({idle}) ? "Job active · browse only" : "Playback unavailable"',
                   f'({listed}) && (!{selectable} || !({idle}) || !{playable})')
    reason['style']['text_role']='caption'
    recent_empty=message('No recent files here',None,'false')
    bind_file_rows(table, recent_empty, 34, 56)
    detail=message('File', 'screen.more_path ?? ""', viewed)
    detail.update(id='file_detail')
    size=message('Size',None,viewed)
    size['style']['text_role']='caption'
    size['bindings']={'text':'(at(machine.job_listing.details, screen.more_path) ?? "") == "" ? "No longer listed" : substr(at(machine.job_listing.details, screen.more_path), len(screen.more_path))'}
    candidate=node('container',id='file_candidate',layout={'gap':6,'shrink':0},visible_when=viewed,
                   children=[detail,size,choose,dismiss])
    region=node('container',id='file_rows',layout={'grow':1,'basis':0,'min_height':0,'min_width':0,'overflow':'scroll','gap':4},
                children=[active,manual_form,filtered,empty,partial,reason,recent_empty,table])
    recent_empty['id']='file_recent_empty'
    browser=node('container',id='file_browser',layout={'gap':4,'shrink':0},
                 children=[tools,inspect,review,region,candidate])
    return [browser]
