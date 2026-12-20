/* Provide the section boundaries that ELF linkers synthesize automatically. */
SECTIONS {
    fxdata ALIGN(__section_alignment__) : { __start_fxdata = .; *(fxdata) __stop_fxdata = .; }
    fxzero ALIGN(__section_alignment__) : { __start_fxzero = .; *(fxzero) __stop_fxzero = .; }
}
INSERT AFTER .data;
