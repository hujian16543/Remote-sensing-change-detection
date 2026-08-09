#include "spatial/tiff_io.hpp"
#include <iostream>

using namespace std;
int main(int argc, char *argv[] ){
    if (argc < 2) {
        cerr << "用法: " << argv[0] << " <tif文件路径>" << endl;
        return -1;
    }
    auto data = read_raster(argv[1]);
    // ... 其余不变 ...

    if(data.width == 0){
        cerr<<"读取失败"<<endl;
        return -1;
    }

    cout<<"width:"<<data.width<<endl;
    cout<<"height:"<<data.height<<endl;
    cout<<"band_count:"<<data.band_count<<endl;
    cout<<"projection:"<<data.projection.substr(0,50)<<"..."<<endl;

    cout<<"左上角像素[0,0]:"
    <<data.pixels[0]<<','
    <<data.pixels[256*256]<<','
    <<data.pixels[256*256*2]<<endl;

    return 0;
}