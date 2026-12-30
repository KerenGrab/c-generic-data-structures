# JerryBoree | Generic Data Structures in C

**Advanced Programming · Assignment 3 · Ben-Gurion University of the Negev**

I built JerryBoree for a C99 course assignment on generic abstract data types (ADTs), function pointers and memory management. The program runs a daycare registry from the command line. It lists Jerries in arrival order, finds one by ID and groups them by physical characteristics.

## One Jerry, three ways to find it

In the example, `J003` arrives third and gets a height of 180. The **arrival list owns the record** and frees it when `J003` leaves. The dashed arrows show how both indexes borrow pointers to that same record.

```mermaid
flowchart TD
    accTitle: Three paths to J003
    accDescr: The arrival list owns J003. The ID index and the Height group point to the same record.
    I["ID index"] -->|J003| K["KeyValuePair"]
    A["Arrival list"] -->|position 3| L["List node"]
    C["Characteristic index"] -->|Height| V["List of three matches"]
    K -.->|value| J("J003 · happiness 80")
    L ==>|owns| J
    V -.->|third node| J
    classDef index fill:#EDE9FE,stroke:#8462BC,color:#3E296C
    classDef owner fill:#D5F5EF,stroke:#188878,color:#084E45
    classDef record fill:#FFE1EB,stroke:#C34371,color:#79183D,stroke-width:2px
    class I,K,C,V index
    class A,L owner
    class J record
```

**Why use `Height` as the key?** The name identifies the group. Each record holds its own measurement. To find the closest match, menu option `5` compares only the Jerries in that group.

## Run the example

From the repository root on Linux or WSL, build with GCC and Make.

```bash
make
./JerryBoree 2 examples/configuration.txt < examples/input.txt
```

The `2` is the number of planets in [configuration.txt](examples/configuration.txt). The program reads the following choices from [input.txt](examples/input.txt).

| Menu input | What changes |
| --- | --- |
| `7 1` | List the two starting records, `J001` and `J002`. |
| `1 J003 Earth C-300 80` | Admit `J003` and add its ID to the index. |
| `2 J003 Height 180` | Add the measurement and append a pointer to the `Height` list. |
| `7 2 Height` | Show `J001` (175), `J002` (165) and `J003` (180), in that order. |
| `4 J003`, then `7 1` | Remove `J003` by ID. The arrival list again contains `J001` and `J002`. |
| `9` | Release the remaining records and close the daycare. |

<details>
<summary>See the output for J003 and try an interactive session</summary>

```text
Jerry , ID - J003 :
Happiness level : 80
Origin : C-300
Planet : Earth (100.00,200.00,300.00)
Jerry's physical Characteristics available :
        Height : 180.00
```

Run `./JerryBoree 2 examples/configuration.txt` to enter the same choices yourself. The program reads whitespace-separated words, so a space or a newline can separate inputs.

</details>

<details>
<summary>Build with CMake or CLion</summary>

```bash
cmake -S . -B build
cmake --build build
./build/JerryBoree 2 examples/configuration.txt < examples/input.txt
```

In CLion, select the [JerryBoree target](CMakeLists.txt), set the working directory to the repository root and pass `2 examples/configuration.txt` as program arguments.

</details>

## What gets copied, and what gets shared?

Just before removal, three pointers lead to the Jerry at **`0x500`**. The addresses below are illustrative. Follow a solid arrow to see what its source owns, or a dashed arrow to see what it borrows.

```mermaid
flowchart TD
    accTitle: Ownership of J003 immediately before removal
    accDescr: The tables copy their text keys. The Jerry owns its ID, origin and characteristics. The origin borrows Earth from the planet array.
    ID["ID pair"] -->|key| IK["J003 · 0x200"]
    ID -.->|value| J("Jerry · 0x500")
    N["Arrival node"] ==>|data| J
    H["Height pair"] -->|value| V["Value list · 0xB50"]
    H -->|key| HK["Height · 0xB00"]
    V -.->|third node| J
    J -->|id| S["J003 · 0x600"]
    J -->|origin| O["Origin · 0x400"]
    J -->|characteristics| A["Array · 0x800"]
    O -->|dimension| D["C-300"]
    O -.->|planet| E["Earth · 0x900"]
    P["Planet array"] --> E
    A -->|slot 0| F["Value 180 · 0xA00"]
    F -->|name| T["Height · 0xA50"]
    classDef key fill:#EDE9FE,stroke:#8462BC,color:#3E296C
    classDef owned fill:#D5F5EF,stroke:#188878,color:#084E45
    classDef record fill:#FFE1EB,stroke:#C34371,color:#79183D,stroke-width:2px
    class ID,H,IK,HK,V key
    classDef planet fill:#FFF0C8,stroke:#BC8423,color:#674100
    class P,E planet
    class N,S,O,A,F,T,D owned
    class J record
```

- **Copied keys.** The ID table owns the text `J003` at `0x200`. The record owns its ID at `0x600`. Likewise, the key `Height` at `0xB00` and the [characteristic name](Jerry.h) at `0xA50` are separate strings.
- **Shared planet.** The origin holds a pointer to Earth. The daycare owns the planet, so removing `J003` keeps Earth available to `J001`.

In [JerryBoreeMain.c](JerryBoreeMain.c), `createDaycare` passes a pair of callbacks to each container. Both indexes and the arrival list store the address returned by `keepSameJerry`. The **free callback** determines which one releases the object.

| Stored item | Copy callback | Free callback |
| --- | --- | --- |
| Jerry in the arrival list | `keepSameJerry` | `destroyJerryElement` |
| Jerry in either index | `keepSameJerry` | `leaveJerryAlive` |
| String key in either table | `copyText` | `freeText` |

**Why remove the arrival node last?** Both indexes still need a valid record during cleanup. [removeJerryFromDaycare](JerryBoreeMain.c) uses the characteristic names to remove the borrowed pointers, then deletes the ID entry. Finally, deleting the arrival node calls [destroyJerry](Jerry.c) once.

## Two different jobs for a linked list

Each [LinkedList](LinkedList.c) node has a `data` pointer and a `next` pointer. In a **bucket chain**, each node holds a key-value pair. In a **value list**, each node points to a Jerry. The collision example adds `J200` for illustration. The supplied input uses only `J001` through `J003`.

```mermaid
flowchart LR
    accTitle: A collision chain and a list of matching Jerries
    accDescr: Bucket 2 holds two different ID pairs. One Height key maps to three list nodes, each pointing to a Jerry.
    B["ID bucket 2"] -->|head| P["Pair · J003"]
    P -->|next| Q["Pair · J200"]
    H["Key · Height"] -->|list| A["J001"]
    A -->|next| D["J002"]
    D -->|next| F["J003"]
    classDef key fill:#EDE9FE,stroke:#8462BC,color:#3E296C
    classDef node fill:#D5F5EF,stroke:#188878,color:#084E45
    classDef record fill:#FFE1EB,stroke:#C34371,color:#79183D,stroke-width:2px
    class B,H key
    class A,D,Q node
    class P,F record
```

**One ID, one record.** In the 101-bucket `jerriesById` table, both `J003` and `J200` map to bucket 2. [HashTable.c](HashTable.c) walks that chain and compares keys to find the right pair. This collision strategy is called *separate chaining*.

**One characteristic, many records.** In `jerriesByCharacteristic`, the [multi-value table](MultiValueHashTable.c) maps `Height` to a list. The list preserves the order in which Jerries received that characteristic. Removing the last match also removes the key.

## A closer look at the code

<details>
<summary>How do the modules fit together?</summary>

Arrows point from a module to the components it uses. [JerryBoreeMain.c](JerryBoreeMain.c) connects the domain objects to the containers. [Jerry.c](Jerry.c) creates and releases the objects. The containers operate on `Element`, a `void *` defined in [Defs.h](Defs.h).

```mermaid
flowchart TD
    accTitle: How the application uses the generic containers
    accDescr: The main program connects Jerry to reusable containers. The multi-value table uses a hash table and linked lists. Hash buckets store key-value pairs in linked lists.
    M["JerryBoreeMain.c"] --> J["Jerry"]
    M --> V["MultiValueHashTable"]
    M --> H["HashTable"]
    M --> L["LinkedList"]
    V --> H
    V --> L
    H --> K["KeyValuePair"]
    H --> L
    J --> D["Defs.h · types and callbacks"]
    K --> D
    L --> D
    classDef generic fill:#EDE9FE,stroke:#8462BC,color:#3E296C
    classDef core fill:#D5F5EF,stroke:#188878,color:#084E45
    classDef domain fill:#FFE1EB,stroke:#C34371,color:#79183D
    class J domain
    class V,H,K,L generic
    class M,D core
```

The same node definition works for a bucket chain and a list of matching Jerries.

```c
typedef struct Node_s {
    Element data;
    struct Node_s* next;
} Node;
```

The four generic containers expose opaque pointers. Their implementations keep the fields private and use callbacks to copy, compare, print and free elements. [KeyValuePair](KeyValuePair.c) accepts separate callbacks for the key and value, which lets one pair hold a copied string and a borrowed pointer.

- **Appending.** The tail pointer lets `appendNode` link a prepared node in constant time.
- **Traversal.** A cursor remembers the last position read by `getDataByIndex`, so visiting positions `1` through `n` takes one forward pass. Deletion clears the cursor.
- **Lookup.** With well-distributed keys and a bounded load factor, a hash lookup examines a constant number of pairs on average. A collision chain can grow to include every key. Hashing and comparing strings also take time proportional to their lengths in the worst case.

</details>

<details>
<summary>How does a line in the configuration file become a record?</summary>

On startup, `main` opens the file and calls `createDaycare`. The [reader](JerryBoreeMain.c) switches sections at `Jerries` and checks indentation before trimming spaces. It remembers the most recent Jerry, so the indented line `Height:175` attaches to `J001`.

```mermaid
flowchart TD
    accTitle: Routing data lines from the configuration file
    accDescr: The reader loads planets, admits a Jerry or adds a characteristic to the most recent Jerry, depending on the section and indentation.
    R["readConfigurationFile"] --> L["readFileLine"]
    L -->|data line| B{"Line type"}
    B -->|planet| P["readPlanetLine"]
    B -->|Jerry| J["readJerryLine"]
    B -->|indented| C["readCharacteristicLine"]
    P --> A["Planet array"]
    J --> F["admitJerry"]
    C --> G["addCharacteristicToJerry"]
    classDef fn fill:#EDE9FE,stroke:#8462BC,color:#3E296C
    classDef target fill:#D5F5EF,stroke:#188878,color:#084E45
    class P,J,C fn
    class A,F,G target
```

After loading the file, `main` closes it and calls `runMenu`. Menu options `1` and `2` reuse the same admission and characteristic helpers. On exit, `destroyDaycare` releases the characteristic index, the ID index, the arrival list and finally the planets.

</details>

<details>
<summary>What does Make rebuild when a file changes?</summary>

The [makefile](makefile) compiles six source files separately and links the resulting object files into one executable. This rule builds one of the six.

```makefile
Jerry.o: Jerry.c Jerry.h Defs.h
	gcc -std=c99 -Wall -c Jerry.c
```

```mermaid
flowchart TD
    accTitle: Separate compilation and linking with Make
    accDescr: The rule for Jerry.o depends on Jerry.c, Jerry.h and Defs.h. The linker combines Jerry.o and five other object files to create JerryBoree.
    C["Jerry.c"] --> G["Compile Jerry.c"]
    H["Jerry.h"] --> G
    D["Defs.h"] --> G
    G --> O["Jerry.o"]
    O --> L["Link six objects"]
    R["Five other object files"] --> L
    L --> X("JerryBoree")
    classDef step fill:#EDE9FE,stroke:#8462BC,color:#3E296C
    classDef output fill:#D5F5EF,stroke:#188878,color:#084E45
    class G,L step
    class O,X output
```

`Jerry.o` is the target, the three files on the first line are its prerequisites, and the indented command is the recipe. After a full build, editing `Jerry.c` triggers one compilation and a relink. Editing `Jerry.h` rebuilds two objects, `Jerry.o` and `JerryBoreeMain.o`. Editing `Defs.h` rebuilds all six.

| Flag | Purpose |
| --- | --- |
| `-std=c99` | Select C99, which allows the project's own `bool`, `true` and `false` definitions. |
| `-Wall` | Enable common compiler warnings. |
| `-c` | Compile a source file to an object file without linking. |
| `-o JerryBoree` | Name the executable produced by the linker. |

Use `make Jerry.o` to build just that target or `make clean` to remove the object files and executable.

</details>

## Verification

I compared the program's output with the expected output for the course sample. They matched after normalizing line endings. I also ran Valgrind Memcheck 3.22.0 on Ubuntu under WSL.

| Run | Allocations | Frees | Heap bytes at exit | Errors reported |
| --- | ---: | ---: | ---: | ---: |
| Example in this repository | 61 | 61 | 0 | 0 |
| Course sample, tested locally | 146 | 146 | 0 | 0 |

After running `make`, you can repeat the memory check on the example.

```bash
valgrind --leak-check=full --show-leak-kinds=all \
  ./JerryBoree 2 examples/configuration.txt < examples/input.txt > /dev/null
```

These results cover the two runs above. Allocation counts can vary by environment.
