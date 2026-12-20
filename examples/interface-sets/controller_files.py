"""One continuous, path-keyed file table for every controller interface."""

def controller_files(node, text, button, nav, req, input_field, idle):
    listed = '(len(machine.job_listing.items) ?? 0) > 0'
    selectable = '(at(machine.capabilities, "job.select") ?? false)'
    playable = '(at(machine.capabilities, "job.start") ?? false)'
    selecting = '(screen.job_select_delivery ?? "") == "pending"'
    delivery = '(screen.job_start_delivery ?? "")'
    available = f'({idle}) && !({selecting}) && {delivery} != "pending"'
    current = 'machine.job.state == "selected" && (machine.job.path ?? "") != ""'
    playing = '(screen.play_path ?? "") != ""'
    identity = 'concat(text(machine.session_id ?? -1), ":", text(machine.connection_epoch ?? 0))'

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

    def column(identifier, field, label):
        path = 'screen.draft_'+identifier
        enabled = 'true'
        if field in ('items','sizes','more'):
            # Only directories have an entry in the folder map.
            folder = f'(at(machine.job_listing.folders, {path}) ?? false) == true'
            actions = [{'kind':'machine_request','if':folder,'intent':{'kind':'job_list','path':{'expr':path}}},
                       {**write('inspected_path',f'(screen.inspected_path ?? "") == {path} ? "" : {path}'),'if':f'!({folder})'}]
            if field == 'more':
                actions = [{**write('inspected_path',path),'if':f'!({folder})'},
                           {**write('more_path',f'(screen.more_path ?? "") == {path} ? "" : {path}'),'if':f'!({folder})'}]
        else:
            enabled = f'{available} && {selectable}'
            valid = f'at(machine.job_listing.selectable, {path}) == true'
            needs_selection = f'!(machine.job.state == "selected" && machine.job.path == {path})'
            actions = [{**write('job_path',path,'session'),'if':valid}]
            if field=='play_actions':
                enabled += f' && {playable} && {delivery} != "uncertain" && {delivery} != "acknowledged"'
                actions += [{**write(key,expr),'if':valid} for key,expr in (
                    ('play_path',path),('play_connection',identity))]
            actions.append({**select_request(path), 'if':f'({valid}) && ({needs_selection})'})
        return node('list', id=identifier, window_size=4096,
                    extensions={'smoothie-control:equal-rows':True},
                    layout={'height':0,'shrink':0, **({'grow':1,'basis':0,'min_width':0} if field=='items' else {'width':106 if field=='sizes' else 56})},
                    style={'text_role':'body' if field in ('items','sizes') else 'section',
                           'foreground':'foreground' if field=='items' else 'accent',
                           'background':'surface' if field=='items' else 'raised','radius':8,'border_width':0},
                    enabled_when=enabled, a11y={'label':label},
                    bindings={'items':'machine.job_listing.'+field,'height':'(len(machine.job_listing.items) ?? 0) * 56',
                              'selected_key':{'sizes':'screen.inspected_path ?? ""','more':'screen.more_path ?? ""','items':'screen.inspected_path ?? ""','select_actions':'machine.job.path ?? ""',
                                              'play_actions':'screen.play_path ?? ""'}[field]},
                    events={'change':actions,'submit':actions})

    headings = [text('File'),
                text('Size'),text('Play'),text('More')]
    for index, title in enumerate(headings):
        title['layout'].update(**({'width':106 if index==1 else 56} if index else {'basis':0,'grow':1,'min_width':0}))
        title['style'].update(text_role='caption',foreground='muted')
        title.update(text_align='center' if index else 'start',max_lines=1,overflow='ellipsis')
    table = row([column('controller_files','items','Inspect file path'),
                 column('file_size','sizes','File size'),
                 column('file_play','play_actions','Review file for playback'),
                 column('file_more','more','More file actions')], id='file_table',visible_when=listed)
    # Selection remains separate from playback. More exposes the exact path and the non-playing action.
    valid_more = '(screen.more_path ?? "") != "" && at(machine.job_listing.selectable, screen.more_path) == true'
    choose = button('Select file',[write('job_path','screen.more_path','session'),select_request('screen.more_path'),write('more_path','""')],f'{available} && {selectable}')
    dismiss = button('Close',[write('more_path','""')])
    for control in (choose,dismiss):
        control['layout'].update(grow=1,basis=0,min_width=0)
    actions = row([choose,dismiss],id='file_more_actions',visible_when=valid_more)
    refresh = req('Refresh','job_list',path={'expr':'(machine.job_listing.folder ?? "") != "" ? machine.job_listing.folder : "/sd"'})
    refresh.setdefault('a11y', {})['label'] = 'Refresh files'
    manual = button('Enter path',[write('enter_path','!(screen.enter_path ?? false)')])
    manual.update(visible_when=selectable)
    for action in (refresh,manual):
        action['layout'].update(grow=1,basis=0,min_width=0)
    tools = row([refresh,manual],id='job-list-actions')
    entry = input_field('job_path','Controller file path')
    entry['bindings']['value']='screen.manual_path ?? ""'
    entry['events']['change'][0].update(scope='screen',key='manual_path')
    manual_select=button('Select entered path',[write('job_path','screen.manual_path','session'),select_request('screen.manual_path')],
                         f'(screen.manual_path ?? "") != "" && !({selecting}) && {delivery} != "pending"')
    manual_form=node('container',children=[entry,manual_select],layout={'gap':4,'shrink':0},
                     visible_when=f'{selectable} && (screen.enter_path ?? false)')
    review=nav('Review selected job','job-review')
    review['events']['activate'][0]['arguments']={'return_to':'file_list'}
    review.update(enabled_when=current,visible_when=current,text='Review')
    review['layout'].update(grow=1,basis=0,min_width=0)
    tools['children'].append(review)
    # One line, always there: requests, the tapped file, the current file or the folder, without moving the rows below it.
    selection='(screen.job_select_delivery ?? "")'
    inspected='(screen.inspected_path ?? "") != "" && at(machine.job_listing.selectable, screen.inspected_path) != null && screen.inspected_path != (machine.job.path ?? "")'
    count='(machine.job_listing.count ?? 0)'
    inspect=message('Files',f'{selecting} ? "Selecting file…" : {selection} == "not_sent" ? "Selection not sent" : '
                    f'{selection} == "uncertain" ? "Selection uncertain · check controller" : '
                    f'{inspected} ? at(machine.job_listing.details, screen.inspected_path) : (machine.job.path ?? "") != "" ? concat("Current · ", machine.job.path) : '
                    f'concat(machine.job_listing.folder ?? "", (machine.job_listing.folder ?? "") != "" ? " · " : "", text({count}), '
                    f'{count} == 1 ? " entry" : " entries")',f'({listed}) || ({selecting}) || (machine.job.path ?? "") != "" || {selection} == "not_sent" || {selection} == "uncertain"')
    inspect['id']='file_path_line'
    inspect['style']['text_role']='caption'
    empty=message('No files',f'!{selectable} && !(at(machine.capabilities, "job.list") ?? false) ? "File commands unavailable on this connection." : !(at(machine.capabilities, "job.list") ?? false) ? "Enter the controller path" : machine.job_listing.complete == true ? "No files in this folder" : "No file list · refresh to load"',f'!({listed})')
    partial=message('Partial file list.',None,f'({listed}) && machine.job_listing.complete != true')
    reason=message('Browse only',f'!{selectable} ? "Read only" : !({idle}) ? "Job active · browse only" : "Playback unavailable"',
                   f'({listed}) && (!{selectable} || !({idle}) || !{playable})')
    reason['style']['text_role']='caption'
    handoff=message('Check job status','"Check job status before starting another file"',
                    f'{delivery} == "uncertain" || {delivery} == "acknowledged"')
    browse=node('container',id='file_browser',layout={'gap':6,'shrink':0},visible_when=f'!({playing})',
                children=[tools,manual_form,empty,partial,reason,handoff,inspect,actions,row(headings,visible_when=listed),table])

    # The play icon requests selection only. Start is a second, explicit action
    # against the exact path and controller connection the operator reviewed.
    matches = f'({current}) && machine.job.path == screen.play_path && session.job_path == screen.play_path && screen.play_connection == {identity}'
    still = '(machine.machine_state ?? "") == "Idle"'
    ready = f'{still} && ({matches}) && at(machine.job_listing.selectable, screen.play_path) == true && !({selecting}) && ({delivery} == "" || {delivery} == "not_sent") && {playable}'
    start=button('Start',[{'kind':'machine_request','intent':{'kind':'job_start','path':{'expr':'screen.play_path'}}}],ready)
    start.update(id='file_start',asset='icons/player-play.png')
    cancel=button('Back to files',[write('play_path','""')],f'{delivery} != "pending" && !({selecting})')
    outcome=message('Review file',
        f'{delivery} == "pending" ? "Sending start…" : {delivery} == "acknowledged" ? "Start acknowledged · check job status" : '
        f'{delivery} == "uncertain" ? "Start uncertain · check the machine" : {delivery} == "not_sent" ? "Start not sent" : '
        f'{selecting} ? "Waiting for file selection…" : ({matches}) && !({still}) ? "Start needs an idle machine" : ({matches}) ? "Start this file?" : "Selection not confirmed · return to files"',
        'true')
    filename=text('File','screen.play_path ?? ""')
    filename.update(wrap='char')
    filename['style']['text_role']='button'
    confirm=node('container',id='file_confirmation',layout={'gap':8,'shrink':0},visible_when=playing,
                 children=[filename,outcome,start,cancel,nav('Current job','job')])
    # Narrow displays move both actions above the selected file. Keep their bindings in the shared definition.
    return [browse,confirm]
