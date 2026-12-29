import type { Verdict } from '../model';

export interface CityCase {
    key: string;
    number: number;
    family: string;
    machine: string;
    title: string;
    story: string[];
    width: number;
    height: number;
    steps: number;
    screen: string;
}
export interface CityNote {
    key: string;
    release: string;
    note: string;
    verdict?: Verdict;
    id: string;
}
export interface CityEvent extends CityNote { at: string }
export interface CityData { release: string; cases: CityCase[]; events: CityEvent[] }

/** An unchanged submission ID makes a transport retry safe. */
async function request<T>(input?: CityNote): Promise<T> {
    const options = input ? { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(input) } : {};
    const send = () => fetch('./api/city', options);
    const response = await send().catch(send);
    if (!response.ok) throw new Error((await response.json()).error ?? 'City review unavailable.');
    return response.json();
}

/** Return the active City snapshot and feedback in creation order. */
export const loadCity = () => request<CityData>();
/** Append a note, verdict or both to the selected snapshot. */
export const saveCity = (input: CityNote) => request<CityEvent>(input);
