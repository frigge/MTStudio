
struct KeyValue {
	uint key = ~0;
	uint value = ~0;
};

struct HashTable {
    uint capacity;
    KeyValue table[];
}

#define kEmpty ~0

void hashtable_insert(HashTable inout hashtable, uint key, uint value)
{
    uint slot = wang_hash(key);
    while (true)
    {
        uint prev = atomicCompSwap(hashtable.table[slot].key, kEmpty, key);
        if (prev == kEmpty || prev == key)
        {
            hashtable[slot].value = value;
            break;
        }
        slot = (slot + 1) & (hashtable.capacity-1);
    }
}


uint hashtable_at(HashTable inout hashtable, uint key)
{
    uint slot = wang_hash(key);
    while (true)
    {
        if (hashtable[slot].key == key)
        {
            return hashtable[slot].value;
        }
        if (hashtable[slot].key == kEmpty)
        {
            return kEmpty;
        }
        slot = (slot + 1) & (kHashTableCapacity - 1);
    }
}

void hashtable_delete(HashTable inout hashtable, uint key)
{
    uint slot = wang_hash(key);
    while (true)
    {
        if (hashtable[slot].key == key)
        {
            hashtable[slot].value = kEmpty;
            return;
        }
        if (hashtable[slot].key == kEmpty)
        {
            return;
        }
        slot = (slot + 1) & (kHashTableCapacity - 1);
    }
}