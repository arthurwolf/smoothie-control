// Common files already shipped with the built-in demo. Reuse them in the connected panel.
export const shared_documents=import.meta.glob<string>(['../../examples/shared-screens/**/*.yaml','!../../examples/shared-screens/machine-v1/**'],{eager:true,query:'?raw',import:'default'});
export const shared_icons=import.meta.glob<string>(['../../examples/shared-screens/**/*.png','!../../examples/shared-screens/machine-v1/**'],{eager:true,query:'?inline',import:'default'});
export const shared_licenses=import.meta.glob<string>(['../../examples/shared-screens/**/*.txt','!../../examples/shared-screens/machine-v1/**'],{eager:true,query:'?raw',import:'default'});
