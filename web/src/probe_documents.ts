// Load the probing library in one request, only when declared by the selected family.
export const probe_documents = import.meta.glob<string>('../../examples/shared-screens/machine-v1/probing/**/*.yaml',
 {eager:true,query:'?raw',import:'default'});
