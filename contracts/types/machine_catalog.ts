import data from './machine_catalog.json';

interface Intent {
    kind: string;
    grant: string;
    fields: string[];
    values?: Record<string, string[]>;
}
interface Operation {
    kind: string;
    capability: string;
    evidence: string;
    meaning: string;
    mutating: boolean;
}

const banner = '// Generated from contracts/types/machine_catalog.json by contracts/types/generate.ts.\n';
const quote = (value: string): string => JSON.stringify(value);
const kinds = data.intents.map(intent => intent.kind);
const fields: Record<string, string> = data.fields;

/** Keep the compact native aggregate layout and derive the exact browser union from its operation schema. */
export function intent_declarations(intents: readonly Intent[] = data.intents): {cpp: string; ts: string} {
    const names = intents.map(intent => intent.kind);
    if (!names.includes('refresh_status') || new Set(names).size !== names.length) throw Error('Invalid machine intent list');
    const types: Record<string, [string, string]> = {
        boolean: ['bool', 'boolean'], string: ['std::string', 'string'], number: ['double', 'number'],
        strings: ['std::vector<std::string>', 'readonly string[]'],
        ProbeSelection: ['std::optional<ProbeSelection>', 'ProbeSelection'],
        AbsoluteMoveTarget: ['std::optional<AbsoluteMoveTarget>', 'AbsoluteMoveTarget'],
    };
    const storage = Object.entries(fields).map(([field, type]) => {
        if (!Object.hasOwn(types, type)) throw Error('Unknown storage type ' + type);
        const initial = type === 'boolean' ? '=false' : type === 'number' ? (field === 'index' ? '=1' : '=0') : '';
        const presence = field === 'absolute_target' ? 'bool zero_axes_present=false;\n ' : '';
        return presence + types[type]![0] + ' ' + field + initial + ';';
    });
    const variants = intents.map(intent => {
        const used = new Set<string>();
        const members = intent.fields.map(key => {
            const field = key.replace(/\?$/, '');
            if (used.has(field) || !Object.hasOwn(fields, field)) throw Error('Invalid intent field ' + key);
            used.add(field);
            const values = intent.values?.[field];
            const type = values ? values.map(quote).join('|') : types[fields[field]!]![1];
            return 'readonly ' + key + ':' + type;
        });
        return '{' + ['readonly kind:' + quote(intent.kind), ...members].join(';') + '}';
    });
    return {
        cpp: 'struct MachineIntent {\n enum class Kind{' + names.join(',') + '};\n inline static constexpr const char* names[] = {' + names.map(quote).join(',') + '};\n Kind kind=Kind::refresh_status;\n ' + storage.join('\n ') + '\n};',
        ts: 'export type MachineIntent =\n ' + variants.join('\n | ') + ';',
    };
}

/** Emit generation-pinned descriptions. Command serialization remains subject to each host's runtime checks. */
export function machine_outputs(abi_operations: readonly string[]): Map<string, string> {
    const out = new Map<string, string>();
    const cpp = 'native/machine/src/protocol/';
    const ts = 'packages/machine/src/protocol/';
    const header = banner + '#include "internal/protocol.hpp"\nnamespace smoothie_control::machine_detail {\n';
    const row = (op: Operation): string => '{' + [op.kind,op.capability,op.evidence,op.meaning].map(quote).join(',') + ',' + op.mutating + '}';
    out.set(cpp+'supported_operations.cpp', header+'std::vector<OperationSpec> supported_operations(){return {\n '+data.operations.map(row).join(',\n ')+'\n};}\n}\n');
    out.set(ts+'supported_operations.ts', banner+"import type { OperationSpec } from './profile_types';\nexport const supported_operations: readonly OperationSpec[] = Object.freeze([\n "+data.operations.map(op => JSON.stringify(op)).join(',\n ')+ '\n]);\n');
    for (const [generation, profile] of Object.entries(data.profiles)) {
        const all = [...data.operations, ...profile.add];
        const keys = new Set(all.map(op => op.kind));
        if (keys.size !== all.length || profile.command_bytes <= 0) throw Error('Invalid profile ' + generation);
        for (const op of all) {
            if (!op.capability.startsWith('query.') && !kinds.includes(op.kind)) throw Error('Unknown machine operation ' + op.kind);
        }
        let source = header+'ProtocolProfile smoothieware_'+generation+'(){\n auto operations=supported_operations();\n';
        let operations = 'supported_operations';
        for (const [key, change] of Object.entries(profile.overrides) as [string, Pick<Operation,'meaning'|'evidence'>][]) {
            if (!data.operations.some(op => op.kind === key)) throw Error('Unknown profile override ' + key);
            source += ' for(auto& op:operations) if(op.kind=='+quote(key)+'){op.evidence='+quote(change.evidence)+';op.meaning='+quote(change.meaning)+';}\n';
            operations += '.map(op => op.kind === '+quote(key)+' ? {...op, ...'+JSON.stringify(change)+'} : op)';
        }
        for (const op of profile.add) source += ' operations.push_back('+row(op)+');\n';
        if (profile.add.length) operations = '[...'+operations+',\n '+profile.add.map(op => JSON.stringify(op)+' as const').join(',\n ')+']';
        const root = quote(profile.source_root);
        out.set(cpp+'smoothieware_'+generation+'.cpp',source+' return {MachineProfile::Generation::'+generation+','+profile.command_bytes+','+root+',std::move(operations)};\n}\n}\n');
        out.set(ts+'smoothieware_'+generation+'.ts',banner+"import type { ProtocolProfile } from './profile_types';\nimport { supported_operations } from './supported_operations';\nexport const smoothieware_"+generation+': ProtocolProfile = Object.freeze({\n generation:'+quote(generation)+', command_bytes:'+profile.command_bytes+', source_root:'+root+',\n operations:'+operations+'\n});\n');
    }
    const machine = Object.fromEntries(data.intents.map(intent => [intent.kind, intent.grant]));
    const capabilities = [...new Set([...Object.values(data.plugin), ...Object.values(machine)])];
    const expected = [...Object.keys(data.plugin), 'machine.request', 'lifecycle.finish'].sort();
    if (JSON.stringify(expected) !== JSON.stringify([...abi_operations].sort())) throw Error('Incomplete plugin capability mapping');
    const pairs = (entries: Record<string,string>): string => Object.entries(entries).map(([k,v]) => '{'+quote(k)+','+quote(v)+'}').join(',\n ');
    out.set('native/plugins/src/capability_tables.hpp', banner+'#pragma once\n#include <map>\n#include <set>\n#include <string>\nnamespace smoothie_control::plugins {\ninline const std::set<std::string> registry={'+capabilities.map(quote).join(',')+'};\ninline const std::map<std::string,std::string> families={\n '+pairs(data.plugin)+'};\ninline const std::map<std::string,std::string> machine_grants={\n '+pairs(machine)+'};\n}\n');
    out.set('packages/plugins/src/capability_tables.ts', banner+'export const CAPABILITIES:readonly string[] = '+JSON.stringify(capabilities)+';\nexport const families = '+JSON.stringify({...data.plugin,'lifecycle.finish':'lifecycle'},null,4)+';\nexport const machine_grants = new Map<string,string>(Object.entries('+JSON.stringify(machine,null,4)+'));\n');
    return out;
}
