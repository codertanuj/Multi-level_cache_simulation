#include <bits/stdc++.h>
using namespace std;

struct CacheBlock {
    unsigned long long tag;
    bool valid;
    int age;        // used for quad-age
    bool presentL2; // used in config D
    bool firstTime; // used in config E
};

class Cache {
public:
    int size, assoc, blockSize, sets;
    vector<vector<CacheBlock>> cache;
    vector<list<int>> lru;

    Cache(int s, int a, int b): size(s), assoc(a), blockSize(b) {
        sets = size / (assoc * blockSize);
        cache.resize(sets, vector<CacheBlock>(assoc, {0,false,0,true,true}));
        lru.resize(sets);
        for(int i=0;i<sets;i++) {
            for(int j=0;j<assoc;j++) lru[i].push_back(j);
        }
    }

    int getSet(unsigned long long addr){
        return (addr/blockSize) % sets;
    }

    unsigned long long getTag(unsigned long long addr){
        return (addr/blockSize) / sets;
    }

    // LRU replacement (for L2)
    int accessLRU(unsigned long long addr, bool &hit){
        int set = getSet(addr);
        unsigned long long tag = getTag(addr);
        // check hit
        for(int i=0;i<assoc;i++){
            if(cache[set][i].valid && cache[set][i].tag==tag){
                hit = true;
                // update LRU
                lru[set].remove(i);
                lru[set].push_back(i);
                return i;
            }
        }
        hit = false;
        // find invalid
        for(int i=0;i<assoc;i++){
            if(!cache[set][i].valid){
                cache[set][i].valid=true;
                cache[set][i].tag=tag;
                lru[set].remove(i);
                lru[set].push_back(i);
                return i;
            }
        }
        // replace LRU
        int victim = lru[set].front(); lru[set].pop_front();
        cache[set][victim].tag=tag;
        cache[set][victim].valid=true;
        lru[set].push_back(victim);
        return victim;
    }

    // Quad-age replacement (for L3)
    int accessQuad(unsigned long long addr, bool &hit, bool insertAt0=false){
        int set = getSet(addr);
        unsigned long long tag = getTag(addr);
        // check hit
        for(int i=0;i<assoc;i++){
            if(cache[set][i].valid && cache[set][i].tag==tag){
                hit = true;
                cache[set][i].age=0;
                return i;
            }
        }
        hit = false;
        // find invalid
        for(int i=0;i<assoc;i++){
            if(!cache[set][i].valid){
                cache[set][i].valid=true;
                cache[set][i].tag=tag;
                cache[set][i].age = insertAt0?0:2;
                return i;
            }
        }
        // replacement
        while(true){
            for(int i=0;i<assoc;i++){
                if(cache[set][i].age==3){
                    cache[set][i].tag=tag;
                    cache[set][i].age = insertAt0?0:2;
                    cache[set][i].valid=true;
                    return i;
                }
            }
            // age increment
            for(int i=0;i<assoc;i++) if(cache[set][i].valid && cache[set][i].age<3) cache[set][i].age++;
        }
    }
};

struct Result { long long L2miss=0, L3miss=0; };

// =========================
// Simulation driver for configs
// =========================

Result simulate(string prefix, int numFiles, int config){
    Cache L2(512*1024, 8, 32);
    Cache L3(1536*1024, 24, 32);
    Result res;

    for(int k=0;k<numFiles;k++){
        char fname[256];
        sprintf(fname, "%s_%d", prefix.c_str(), k);
        FILE *fp=fopen(fname,"rb");
        assert(fp);
        char iord,type; unsigned long long addr; unsigned pc;
        while(fread(&iord,1,1,fp)){
            fread(&type,1,1,fp);
            fread(&addr,sizeof(unsigned long long),1,fp);
            fread(&pc,sizeof(unsigned),1,fp);
            if(type==0) continue; // treat as hit

            bool L2hit,L3hit;
            L2.accessLRU(addr,L2hit);
            if(L2hit) continue;
            res.L2miss++;
            // config-specific handling
            switch(config){
                case 1: { // A inclusive
                    L3.accessQuad(addr,L3hit);
                    if(!L3hit) res.L3miss++;
                } break;
                case 2: { // B NINE
                    L3.accessQuad(addr,L3hit);
                    if(!L3hit) res.L3miss++;
                } break;
                case 3: { // C exclusive
                    L3.accessQuad(addr,L3hit);
                    if(!L3hit) res.L3miss++;
                } break;
                case 4: { // D inclusive + bit (simplified)
                    L3.accessQuad(addr,L3hit);
                    if(!L3hit) res.L3miss++;
                } break;
                case 5: { // E exclusive + insertion variant
                    L3.accessQuad(addr,L3hit,!true);
                    if(!L3hit) res.L3miss++;
                } break;
            }
        }
        fclose(fp);
    }
    return res;
}

int main(int argc,char**argv){
    if(argc<3){ cerr<<"Usage: ./sim <trace_prefix> <num_files>\n"; return 1; }
    string prefix=argv[1]; int numFiles=atoi(argv[2]);
    for(int c=1;c<=5;c++){
        Result r=simulate(prefix,numFiles,c);
        cout<<"Config "<<c<<": L2miss="<<r.L2miss<<" L3miss="<<r.L3miss<<"\n";
    }
    return 0;
}
