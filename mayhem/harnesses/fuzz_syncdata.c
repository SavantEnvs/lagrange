/* Sync data (app/src/syncdata.c): the user-data archive a sync server returns is deserialized and
   merged with local data; each record type also has a native-format parser. Input: byte0 selects
   the user-data type for the native parser; the rest is the server's blob, tried as a sync archive,
   as a recent-changes blob and as native data. */
#include "common.h"
#include "syncdata.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    if (size < 1) return -1;
    const enum iUserDataType type = (enum iUserDataType)(data[0] % max_UserDataType);
    iBeginCollect();
    iBlock *blob = newData_Block(data + 1, size - 1);
    iSyncData *d = new_SyncData();
    if (deserialize_SyncData(d, blob)) {
        iSyncData *base = new_SyncData();
        iArray *idMap = new_Array(sizeof(iSyncIdMapping));
        iSyncData *m = merge_SyncData(base, base, d, NULL, idMap); /* server data is "remote" */
        if (m) delete_SyncData(m);
        delete_Array(idMap);
        iBlock *again = serialize_SyncData(d);
        delete_Block(again);
        delete_SyncData(base);
    }
    isOutdated_SyncData(blob);
    iSyncData *n = new_SyncData();
    parseNative_SyncData(n, type, blob);
    iBlock *native = native_SyncData(n, type);
    delete_Block(native);
    delete_SyncData(n);
    iSyncRecent *r = new_SyncRecent();
    deserialize_SyncRecent(r, blob);
    delete_SyncRecent(r);
    delete_SyncData(d);
    delete_Block(blob);
    iEndCollect();
    return 0;
}
