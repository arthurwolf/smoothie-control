import type {FavoriteConfiguration,Result} from '@smoothie-control/contracts';
import {validate_favorite_configuration} from '@smoothie-control/core';
import {boundary_error,failure,success} from '../result';
import type {BrowserDatabase} from './browser_database';

const KEY='favorites.v1';
/** One scheme-independent record, separate from appearance and the editable favorites YAML screen. */
export class FavoritesRepository {
 constructor(private readonly database:BrowserDatabase){}
 async read():Promise<Result<FavoriteConfiguration>> {
  try {
   const record=await this.database.settings.get(KEY);
   if(!record)return success({version:1,entries:[]});
   if(record.version!==1)return failure('favorites_version','Saved favorites use an unsupported version. Their data was preserved.',false);
   let value:unknown;
   try {value=JSON.parse(record.value);}catch{return failure('favorites_invalid','Saved favorites could not be read. Their data was preserved.',false);}
   return validate_favorite_configuration(value)?success(value):failure('favorites_invalid','Saved favorites are invalid or use a newer version; their data was preserved.',false);
  }catch(error){return {ok:false,error:boundary_error(error,'Read favorites')};}
 }
 async write(value:FavoriteConfiguration):Promise<Result<void>> {
  if(!validate_favorite_configuration(value))return failure('favorites_invalid','Use at most 32 uniquely identified screen or macro favorites with valid labels and targets.',false);
  const serialized=JSON.stringify(value);
  try {
   return await this.database.transaction('rw',this.database.settings,async()=>{
    const previous=await this.read();if(!previous.ok)return previous;
    await this.database.settings.put({key:KEY,version:1,value:serialized});
    if((await this.database.settings.get(KEY))?.value!==serialized)throw Error('Favorites readback failed; transaction aborted.');
    return success(undefined);
   });
  }catch(error){return {ok:false,error:boundary_error(error,'Save favorites')};}
 }
}
