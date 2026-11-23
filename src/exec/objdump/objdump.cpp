// Copyright 2024 Luis Hsu, Jack Lin. All rights reserved.
// Use of this source code is governed by a BSD-style
// license that can be found in the LICENSE file.

#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>

#include <WasmVM.hpp>
#include <exception.hpp>

#include "../CommandParser.hpp"
#include "../color.hpp"
#include "objdump.hpp"

using namespace WasmVM;
using namespace Objdump;

int main(int argc, char const *argv[]){  
    // Parse argv
    CommandParser args(argc, argv, {
        CommandParser::Optional("--dump_raw", "dump raw data", "-d"),
        CommandParser::Optional("--dump_version", "Show version", "-dv"),
        CommandParser::Optional("--parse_only", "Parse without output (for testing)", "-po"),

        CommandParser::Fixed("input_file", "Input file in WebAssembly binary format"),
    },
        "wasmdump : WasmVM dump wasm"
    );
    // Warnings
    Exception::Warning::regist([](std::string message){
        std::cerr << COLOR_Warning ": " << message << std::endl;
    });
    // version
    if(args["version"]){
        std::cerr << "Wasm dump version " WASMVM_VERSION << std::endl;
        return 0;
    }
    // input file
    if(!args["input_file"]){
        std::cerr << "wasmdump : " COLOR_Error ": no input file" << std::endl;
        return -1;
    }
    // Input path
    std::filesystem::path input_path(std::get<std::string>(args["input_file"].value()));
    if(!std::filesystem::exists(input_path)){
        std::cerr << "wasmdump : " COLOR_Error ": no such file '" << input_path.string() << "'" << std::endl;
        return -1;
    }

    bool parse_only = args["parse_only"].has_value();

    try {
        std::ifstream st(input_path, std::ios::binary);
        Stream stream(st);
        Dumper dumper(st);
    	
        if(args["dump_raw"]){
            if(!parse_only) std::cout << "Address: byte" << std::endl;
            std::cout << stream;
            st.close();
            return 0;
        }

        Bytes magic(4);
        stream >> magic;
        if(!parse_only){
            dumper.print_address(std::cout, magic);
            std::cout << magic << " ; WASM_BINARY_MAGIC" << std::endl;
        }

        Bytes version(4);
        stream >> version;
        if(!parse_only){
            dumper.print_address(std::cout, version);
            std::cout << version << " ; WASM_BINARY_VERSION" << std::endl;
        }

        while(stream.get_istream().peek() != EOF){
            u32_t section_id = stream.peek_section(stream);

            switch(section_id){
                case 0x01: {
                    if(!parse_only) std::cout << ";; type section" << std::endl;
                    TypeSection funcs(stream);
                    stream >> funcs;
                    if(!parse_only) std::cout << funcs;
                    break;
                }
                case 0x02: {
                    if(!parse_only) std::cout << ";; import section" << std::endl;
                    ImportSection import(stream);
                    stream >> import;
                    if(!parse_only) std::cout << import;
                    break;
                }
                case 0x03: {
                    if(!parse_only) std::cout << ";; function section" << std::endl;
                    FunctionSection function(stream);
                    stream >> function;
                    if(!parse_only) std::cout << function;
                    break;
                }
                case 0x04: {
                    if(!parse_only) std::cout << ";; table section" << std::endl;
                    TableSection table(stream);
                    stream >> table;
                    if(!parse_only) std::cout << table;
                    break;
                }
                case 0x05: {
                    if(!parse_only) std::cout << ";; memory section" << std::endl;
                    MemorySection memory(stream);
                    stream >> memory;
                    if(!parse_only) std::cout << memory;
                    break;
                }
                case 0x06: {
                    if(!parse_only) std::cout << ";; global section" << std::endl;
                    GlobalSection global(stream);
                    stream >> global;
                    if(!parse_only) std::cout << global;
                    break;
                }
                case 0x07: {
                    if(!parse_only) std::cout << ";; export section" << std::endl;
                    ExportSection export_(stream);
                    stream >> export_;
                    break;
                }
                default: {
                    // Sections not implemented by the dumper still need to be skipped
                    // so parsing can continue through the remaining wasm sections.
                    stream.get_istream().get();
                    Bytes section_size = stream.get_u32(stream);
                    u32_t payload_size = stream.to_u32(section_size);
                    stream.get_istream().seekg((std::streamoff)payload_size, std::ios::cur);
                    break;
                }
            }
        }

        if(parse_only){
            std::cerr << "Parse complete: sections parsed successfully" << std::endl;
        }

        st.close();

    }catch(Exception::Exception &e){
        std::cerr << input_path.string() << ": " COLOR_Error ": " << e.what() << std::endl;
        return -1;
    }

    return 0;
}
