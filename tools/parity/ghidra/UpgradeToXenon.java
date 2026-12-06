// Upgrades an existing PowerPC Ghidra program to `PowerPC:BE:64:Xenon` (VMX128)
// and disassembles any undefined instruction gaps left inside function bodies
// where stock PowerPC failed on Xenon VMX128 opcodes (SPVA-12).
//
// Safe to run in `-readOnly` mode (applies in-memory for the session) or
// without `-readOnly` to persist the language upgrade into the `.gpr` project.
//@category ShiftParity

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.address.AddressSetView;
import java.util.HashSet;
import java.util.Set;
import ghidra.program.model.lang.CompilerSpecID;
import ghidra.program.model.lang.Language;
import ghidra.program.model.lang.LanguageID;
import ghidra.program.model.lang.LanguageNotFoundException;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.util.DefaultLanguageService;

public class UpgradeToXenon extends GhidraScript {

  private static final String XENON_LANG_ID = "PowerPC:BE:64:Xenon";
  private static final String XENON_CSPEC_ID = "default";

  @Override
  public void run() throws Exception {
    if (currentProgram == null) {
      printerr("[UpgradeToXenon] no active program");
      return;
    }

    String currentLang = currentProgram.getLanguageID().getIdAsString();
    boolean switched = false;
    if (!XENON_LANG_ID.equals(currentLang)) {
      Language xenonLang;
      try {
        xenonLang = DefaultLanguageService.getLanguageService()
            .getLanguage(new LanguageID(XENON_LANG_ID));
      } catch (LanguageNotFoundException ex) {
        printerr("[UpgradeToXenon] language '" + XENON_LANG_ID
            + "' not installed in Ghidra/Extensions/GhidraXenon: " + ex.getMessage());
        return;
      }

      println("[UpgradeToXenon] switching language " + currentLang + " -> " + XENON_LANG_ID);
      currentProgram.setLanguage(xenonLang, new CompilerSpecID(XENON_CSPEC_ID), false, monitor);
      switched = true;
    } else {
      println("[UpgradeToXenon] program already uses " + XENON_LANG_ID);
    }

    // Re-disassemble undefined instruction gaps inside executable blocks and
    // existing function bodies (left behind when stock PPC hit VMX128 opcodes).
    Listing listing = currentProgram.getListing();
    AddressSet undefinedStarts = new AddressSet();
    int funcsScanned = 0;

    // 1. Scan inside every existing function body for undefined 4-byte aligned gaps.
    FunctionIterator fit = currentProgram.getFunctionManager().getFunctions(true);
    while (fit.hasNext()) {
      if (monitor.isCancelled()) break;
      Function fn = fit.next();
      funcsScanned++;
      AddressSetView body = fn.getBody();
      for (AddressRange range : body) {
        Address cur = range.getMinAddress();
        Address max = range.getMaxAddress();
        while (cur != null && cur.compareTo(max) <= 0) {
          CodeUnit cu = listing.getCodeUnitContaining(cur);
          if (cu instanceof Instruction) {
            cur = cu.getMaxAddress().next();
          } else {
            if ((cur.getOffset() & 3L) == 0L) {
              undefinedStarts.add(cur);
            }
            cur = cur.add(4);
          }
        }
      }
    }

    // 2. Also scan executable .text blocks for any undecoded 4-byte code immediately
    //    following a valid instruction (e.g. truncated basic blocks where VMX128
    //    stopped disassembly before the function body even reached the next instruction).
    AddressSet execRanges = new AddressSet();
    for (MemoryBlock blk : currentProgram.getMemory().getBlocks()) {
      if (blk.isExecute()) {
        execRanges.add(blk.getStart(), blk.getEnd());
      }
    }

    int newlyDisassembled = 0;
    int seedsDisassembled = 0;
    for (AddressRange range : execRanges) {
      Address cur = range.getMinAddress();
      Address max = range.getMaxAddress();
      while (cur != null && cur.compareTo(max) <= 0 && !monitor.isCancelled()) {
        Instruction ins = listing.getInstructionAt(cur);
        if (ins != null) {
          Address nextAddr = ins.getMaxAddress().next();
          if (nextAddr != null && nextAddr.compareTo(max) <= 0
              && (nextAddr.getOffset() & 3L) == 0L
              && listing.getUndefinedDataAt(nextAddr) != null) {
            // Skip zero padding words (0x00000000) between functions.
            try {
              int word = currentProgram.getMemory().getInt(nextAddr);
              if (word != 0) {
                undefinedStarts.add(nextAddr);
              }
            } catch (Exception ignored) {
              // ignore uninitialized memory
            }
          }
          cur = nextAddr;
        } else {
          CodeUnit cu = listing.getDefinedCodeUnitAfter(cur);
          if (cu == null || cu.getMinAddress().compareTo(max) > 0) break;
          cur = cu.getMinAddress();
        }
      }
    }

    // Disassemble all collected undefined code seeds restricted to executable memory,
    // and track affected functions whose bodies may have been truncated at VMX128.
    Set<Address> affectedFuncEntries = new HashSet<>();
    for (AddressRange seedRange : undefinedStarts) {
      if (monitor.isCancelled()) break;
      Address seed = seedRange.getMinAddress();
      if (listing.getInstructionAt(seed) != null) continue;
      DisassembleCommand cmd = new DisassembleCommand(seed, execRanges, true);
      if (cmd.applyTo(currentProgram, monitor)) {
        long nAddr = cmd.getDisassembledAddressSet().getNumAddresses();
        if (nAddr > 0) {
          seedsDisassembled++;
          newlyDisassembled += (int) (nAddr / 4);
          Function prevFn = listing.getFunctionContaining(seed);
          if (prevFn == null && seed.getOffset() >= 4) {
            prevFn = listing.getFunctionContaining(seed.subtract(4));
          }
          if (prevFn != null) {
            affectedFuncEntries.add(prevFn.getEntryPoint());
          }
        }
      }
    }

    int bodiesFixed = 0;
    for (Address entry : affectedFuncEntries) {
      if (monitor.isCancelled()) break;
      Function fn = listing.getFunctionAt(entry);
      if (fn != null) {
        if (CreateFunctionCmd.fixupFunctionBody(currentProgram, fn, monitor)) {
          bodiesFixed++;
        }
      }
    }

    println(String.format(
        "[UpgradeToXenon] DONE: switched=%s, funcs_scanned=%d, seeds_disassembled=%d, approx_new_insns=%d, bodies_fixed=%d",
        switched, funcsScanned, seedsDisassembled, newlyDisassembled, bodiesFixed));
  }
}
