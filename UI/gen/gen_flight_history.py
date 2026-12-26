import sys

#TODO - include comments

def parse_file(fname: str, structs: dict[str, dict[str, str]], defines: dict[str, str]):
    with open(fname) as f:
        telemetry_lines = f.readlines()
    
    active_struct: dict[str, str] = {}
    active_struct_name = ""

    for line in telemetry_lines:
        line = line.split('//')[0].strip().removesuffix(';')
        if line:
            if line.startswith('#define '):
                parts = line.split()
                if len(parts) == 3 and '(' not in parts[1]:
                    defines[parts[1]] = parts[2]
                continue

            if 'struct' in line:
                if '{}' in line: # ignore empty structs
                    continue
                line = line.removeprefix('template <typename Tag>').strip()
                active_struct_name = line.removeprefix('struct').removesuffix('{').strip()
                continue

            if line == '}':
                structs[active_struct_name] = active_struct
                active_struct = {}
                active_struct_name = ""
                continue

            if active_struct_name:
                var_type, var_name = line.split()
                active_struct[var_name] = var_type

            if 'using' in line:
                tagged_name, base_name = line.removeprefix('using').strip().split('=')
                tagged_name = tagged_name.strip()
                base_name = base_name.split('<')[0].strip()
                structs[tagged_name] = structs[base_name]


def gen_history_struct(type_name: str, obj_name: str, svars: dict[str, str], structs: dict[str, dict[str, str]], indent: str, history: bool):
    if type_name:
        type_name = f" {type_name}"
    if obj_name:
        obj_name = f" {obj_name}"

    out = f"{indent}struct{type_name} {{\n"
    for var_name, var_type in svars.items():
        if var_type in structs:
            out += gen_history_struct("", var_name, structs[var_type], structs, indent + "  ", history)
        else:
            if history:
                out += f"{indent}  {var_type} {var_name}[FLIGHT_HISTORY_LENGTH * 2];\n"
            else:
                out += f"{indent}  {var_type} {var_name};\n"
    out += f"{indent}}}{obj_name};\n"
    return out

def gen_expansion(packet_name: str, prefix: str, var_type: str, structs: dict[str, dict[str, str]]):
    out = ""
    if var_type in structs:
        for var_name, new_type in structs[var_type].items():
            out += gen_expansion(packet_name, f"{prefix}.{var_name}", new_type, structs)
    else:
        out += f"  FlightHistory.{packet_name}{prefix}[write_pos] = packet{prefix};\n"
        out += f"  FlightHistory.{packet_name}{prefix}[write_pos + FLIGHT_HISTORY_LENGTH] = packet{prefix};\n"
    return out


def gen_channel_entries(packet_name: str, prefix: str, var_type: str, structs: dict[str, dict[str, str]], defines: dict[str, str]):
    out = ""
    if var_type in structs:
        for var_name, new_type in structs[var_type].items():
            out += gen_channel_entries(packet_name, f"{prefix}.{var_name}", new_type, structs, defines)
    elif var_type == 'float':
        canonical = defines.get(prefix.rsplit('.', 1)[-1], prefix.rsplit('.', 1)[-1])
        if 'unused' not in canonical.lower():
            out += f'  {{"{canonical}", &FlightHistory.{packet_name}{prefix}}},\n'
    return out


flight_data_h_start = """
#pragma once

#include "toad_telemetry.h"
#include "gse_telemetry.h"

// this is a ring buffer to create history graphs
// if packets arrive from earlier to later as ABCDE we store
// [{0 0 0 0} 0 0 0 0] - rs = 0, wp = 0/4
// [A {0 0 0 A} 0 0 0] - rs = 1, wp = 1/5
// [A B {0 0 A B} 0 0] - rs = 2, wp = 2/6
// [A B C {0 A B C} 0] - rs = 3, wp = 3/7
// [{A B C D} A B C D] - rs = 0, wp = 0/4
// [E {B C D E} B C D] - rs = 1, wp = 1/5

#define FLIGHT_HISTORY_LENGTH 1000\n
""".lstrip()

flight_data_h_end = """
extern flight_history_t FlightHistory;

extern int read_start_pos;
extern int read_end_pos;
extern int write_pos;

#define fh_now(x) ((x)[read_end_pos])
#define fh_all(x) (&((x)[read_start_pos]))

void init_fh();

struct fh_channel_t {
  const char *name;
  float (*data)[FLIGHT_HISTORY_LENGTH * 2];
};

extern const fh_channel_t FlightHistoryChannels[];
extern const int NUM_FH_CHANNELS;
"""

flight_data_cpp_start = """
#include "flight_history.h"

flight_history_t FlightHistory;

int read_start_pos; // points to the oldest stored data
int read_end_pos; // points to the most recently written data, always equal to read_start + FLIGHT_HISTORY_LENGTH - 1
int write_pos; // points to the next location to write (same as read_start)

void init_fh() {
  write_pos = 0;
  read_start_pos = write_pos;
  read_end_pos = read_start_pos + FLIGHT_HISTORY_LENGTH - 1;
}
""".lstrip()

flight_data_cpp_end = """
void update_fh_pos() {
  write_pos += 1;
  write_pos %= FLIGHT_HISTORY_LENGTH;
  read_start_pos = write_pos;
  read_end_pos = read_start_pos + FLIGHT_HISTORY_LENGTH - 1;
}
"""

def main():
    parse_fnames = sys.argv[1:]

    telemetry_structs = {'gnc': 'gnc_telemetry_t', 'ec': 'ec_telemetry_t', 'gse': 'gse_telemetry_t'}
    output_struct = 'flight_history_t'
    frame_struct = 'flight_frame_t'
    output_h_fname = 'UI/gen/flight_history.h'
    output_cpp_fname = 'UI/gen/flight_history.cpp'

    structs: dict[str, dict[str, str]] = {}
    defines: dict[str, str] = {}
    for fname in parse_fnames:
        parse_file(fname, structs, defines)


    structs[output_struct] = telemetry_structs
        
    with open(output_h_fname, 'w+') as f:
        f.write(flight_data_h_start)
        f.write(gen_history_struct(output_struct, "", structs[output_struct], structs, "", True))
        f.write('\n')
        f.write(gen_history_struct("flight_frame_t", "", structs[output_struct], {}, "", False))
        f.write(flight_data_h_end)
        for telem_struct in telemetry_structs.values():
            f.write(f"void commit_packet({telem_struct} packet);\n")
        f.write(f"void commit_frame({frame_struct} frame);\n")
        f.write("void update_fh_pos();\n")

    with open(output_cpp_fname, 'w+') as f:
        f.write(flight_data_cpp_start)
        for struct_name, struct_type in telemetry_structs.items():
            f.write(f"\nvoid commit_packet({struct_type} packet) {{\n")
            f.write(gen_expansion(struct_name, "", struct_type, structs))
            f.write(f"}};\n")
        f.write(f"\nvoid commit_frame({frame_struct} frame) {{\n")
        for struct_name in telemetry_structs:
            f.write(f"  commit_packet(frame.{struct_name});\n")
        f.write(f"}};\n")
        f.write(flight_data_cpp_end)
        f.write("\nconst fh_channel_t FlightHistoryChannels[] = {\n")
        for struct_name in ('ec', 'gse'):
            f.write(gen_channel_entries(struct_name, "", telemetry_structs[struct_name], structs, defines))
        f.write("};\n")
        f.write("const int NUM_FH_CHANNELS = (int)(sizeof(FlightHistoryChannels) / sizeof(FlightHistoryChannels[0]));\n")

if __name__ == '__main__':
    main()