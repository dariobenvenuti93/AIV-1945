# Step 2 (Nel Dettaglio): Preparare e Scrivere `aiv-collections` a Mano

In questo passaggio prepariamo la libreria di strutture dati in `extern/aiv-collections/` che useremo per gestire proiettili, nemici, particelle e nuvole di **1945**. Non ci limitiamo a copiare i file: li rendiamo sicuri, estendiamo `aiv_vector` per il game loop e correggiamo due bug nascosti in `aiv_dictionary`.

---

## 1. Copia i file base nella cartella del progetto
Assicurati di essere nella root `game1945/` e copia i tuoi 6 file originali (`aiv_vector.h`, `aiv_vector.c`, `aiv_list.h`, `aiv_list.c`, `aiv_dictionary.h`, `aiv_dictionary.c`) dentro `extern/aiv-collections/`.

> **Nota:** non copiare il vecchio `main.c` di esempio delle collezioni dentro `extern/aiv-collections/`, altrimenti al momento del linking andrà in conflitto con il `main()` del gioco!

---

## 2. Aggiorna `aiv_vector.h` a mano
Apri `extern/aiv-collections/aiv_vector.h` nel tuo editor e fai 3 piccoli interventi ragionati:

1. **Includi `<stddef.h>`** subito sotto `#define AIV_VECTOR_H`:
   ```c
   #include <stddef.h>
   ```
   **Perché:** la struct usa `size_t`, che è definito in `<stddef.h>`. Senza questo include, se un file include `aiv_vector.h` per primo, il compilatore non riconoscerà `size_t`.

2. **Aggiungi `const` ai parametri in sola lettura:**
   - Cambia `void aiv_vector_add(aiv_vector_t* vec, void* item);` in:
     ```c
     void aiv_vector_add(aiv_vector_t* vec, const void* item);
     ```
   - Cambia `void* aiv_vector_at(aiv_vector_t* vec, size_t index);` in:
     ```c
     void* aiv_vector_at(const aiv_vector_t* vec, size_t index);
     ```
   **Perché:** in `DrawBullets(const aiv_vector_t *bullets)` riceveremo un puntatore `const`. Se `aiv_vector_at` non accetta `const aiv_vector_t*`, il compilatore darà warning o errore!

3. **Aggiungi i prototipi delle 2 nuove funzioni** prima di `aiv_vector_destroy`:
   ```c
   void aiv_vector_remove_swap(aiv_vector_t* vec, size_t index);
   void aiv_vector_clear(aiv_vector_t* vec);
   ```

---

## 3. Estendi `aiv_vector.c` riga per riga
Apri `extern/aiv-collections/aiv_vector.c` e scrivi queste 4 modifiche a mano:

### A. Rendi sicuro `realloc` dentro `aiv_vector_add`
Aggiorna la firma con `const void* item` e sostituisci il blocco `if (vec->count == vec->capacity)` con:

```c
if (vec->count == vec->capacity) {
    size_t new_capacity = vec->capacity == 0 ? 8 : vec->capacity * 2;
    void* new_items = realloc(vec->items, new_capacity * vec->item_size);
    if (!new_items) {
        return; /* Se fallisce, vec->items resta intatto: nessun memory leak */
    }
    vec->items = new_items;
    vec->capacity = new_capacity;
}
```
**Cosa stai imparando:** se scrivi direttamente `vec->items = realloc(...)` e la memoria finisce, `realloc` restituisce `NULL` sovrascrivendo l'unico puntatore al vecchio blocco. Usare `new_items` come appoggio evita di perdere la memoria già allocata.

### B. Scrivi `aiv_vector_remove_swap` (rimozione in $O(1)$)
Immagina di avere 4 proiettili nel vettore e di dover rimuovere quello all'indice `1` (`B`):
```text
Prima:  [ A | B | C | D ]   (count = 4)
              ^-- da rimuovere (index = 1), ultimo elemento è D (last_index = 3)

Passo 1: copia D sopra B -> [ A | D | C | D ]
Passo 2: decrementa count -> [ A | D | C ]  (count = 3)
```
Invece di spostare tutti gli elementi a sinistra ($O(n)$), facciamo una sola `memcpy` ($O(1)$). Scrivi la funzione così:

```c
void aiv_vector_remove_swap(aiv_vector_t* vec, size_t index) {
    if (index >= vec->count) {
        return; /* Protezione da indici fuori limite */
    }

    size_t last_index = vec->count - 1;

    /* Se non stiamo già rimuovendo l'ultimo elemento, copiamo l'ultimo al posto di index */
    if (index != last_index) {
        uint8_t* dst = (uint8_t*)vec->items + index * vec->item_size;
        uint8_t* src = (uint8_t*)vec->items + last_index * vec->item_size;
        memcpy(dst, src, vec->item_size);
    }

    vec->count--;
}
```
**Perché il cast a `(uint8_t*)`?** In C standard non puoi fare aritmetica su `void*` (il compilatore non sa quanti byte pesa un `void`). Castando a `uint8_t*` (che pesa esattamente 1 byte), moltiplicare `index * vec->item_size` ti porta al byte esatto dell'elemento desiderato.

### C. Scrivi `aiv_vector_clear`
```c
void aiv_vector_clear(aiv_vector_t* vec) {
    vec->count = 0;
}
```
**Perché è furbo:** quando premi R per ricominciare la partita, non liberiamo la memoria (`free`) per poi riallocarla subito dopo; azzeriamo solo `count` così la `capacity` già pronta sullo heap viene riutilizzata all'istante.

### D. Completa `aiv_vector_destroy` e `aiv_vector_at`
- Aggiorna la firma di `aiv_vector_at` con `const aiv_vector_t* vec`.
- In `aiv_vector_destroy`, aggiungi `vec->capacity = 0;` oltre ad azzerare `items`, `count` e `item_size`.

---

## 4. Caccia ai bug in `aiv_dictionary.h` e `aiv_dictionary.c`
Nel file originale di `aiv_dictionary.c` ci sono **due bug seri** che vale la pena correggere subito (sono ottimi esempi pratici di quello che hai ripassato nei quiz!):

1. **In `aiv_dictionary.h`:** aggiungi `#include <stddef.h>` vicino a `#include <stdint.h>` per avere `size_t` definito ovunque.
2. **Bug 1 (Buffer Overflow) in `aiv_dictionary.c`:**
   Nella riga dello Scenario 1 trovi:
   ```c
   node->key = malloc(sizeof(key_size)); // SBAGLIATO!
   ```
   `sizeof(key_size)` vale sempre `8` (la dimensione di `size_t` su 64 bit), non la lunghezza reale della chiave! Sostituiscilo con:
   ```c
   node->key = malloc(key_size);         // CORRETTO
   ```
3. **Bug 2 (Segmentation Fault!) nello Scenario 2 di `aiv_dictionary.c`:**
   Guarda cosa succede dopo il ciclo `while (node) { ... node = node->next; }`: quando il ciclo termina, **`node` vale `NULL`!** Eppure subito sotto il codice originale scrive:
   ```c
   aiv_dictionary_node_t* new_node = malloc(sizeof(aiv_dictionary_node_t));
   new_node->value = data;
   node->key = malloc(sizeof(key_size)); // CRASH: dereferenzia NULL!
   memcpy(node->key, key, key_size);     // CRASH!
   ```
   Correggilo usando `new_node` e `key_size`:
   ```c
   aiv_dictionary_node_t* new_node = malloc(sizeof(aiv_dictionary_node_t));
   new_node->value = data;
   new_node->key = malloc(key_size);
   memcpy(new_node->key, key, key_size);
   ```

---

## 5. Verifica a mano da terminale (prima di CMake!)
Prima di passare allo Step 3, controlla che i tuoi file compilino senza errori né warning usando solo il compilatore (`-c` produce i file `.o` senza cercare `main`):

```bash
gcc -std=c99 -Wall -Wextra -Wpedantic -c extern/aiv-collections/aiv_vector.c -o /tmp/aiv_vector.o
gcc -std=c99 -Wall -Wextra -Wpedantic -c extern/aiv-collections/aiv_list.c -o /tmp/aiv_list.o
gcc -std=c99 -Wall -Wextra -Wpedantic -c extern/aiv-collections/aiv_dictionary.c -o /tmp/aiv_dictionary.o
```
*(Su Windows con MinGW sostituisci `/tmp/...` con `aiv_vector.o` e poi elimina i `.o` temporanei.)*

Se il terminale non stampa errori, salva subito il lavoro con Git:
```bash
git add extern/aiv-collections/
git commit -m "Step 2: aggiunta e fix aiv-collections (remove_swap, clear, fix dictionary)"
```