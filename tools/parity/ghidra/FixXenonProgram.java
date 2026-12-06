// Pre-decompile Xenon PowerPC program fixup script (SPVA-07 / SPVA-12).
//
// Run as a headless pre-script before ExportDecomp.java (safe under -readOnly,
// where mutations apply in-memory for the session without modifying the .gpr,
// or without -readOnly to persist fixes into the Ghidra project):
//
//   analyzeHeadless <projDir> <projName> -process <program> -noanalysis -readOnly
//     -scriptPath tools/parity/ghidra
//     -preScript FixXenonProgram.java
//     -postScript ExportDecomp.java ...
//
// Actions performed:
//   1. Checks the processor LanguageID / CompilerSpec for Xenon VMX128 SLEIGH
//      support and logs a clear diagnostic if stock PowerPC is active.
//   2. Marks read-only data blocks (.rdata, .pdata, .rodata, .XEXID) non-writable
//      and non-volatile so Ghidra's decompiler substitutes IEEE-754 float/double
//      constants inline instead of opaque _DAT_820xxxxx global loads.
//   3. Applies Xenon MSVC millicode fixups for __savegprlr_14..31,
//      __restgprlr_14..31, __savefpr_14..31, __restfpr_14..31, __savevmx_*,
//      and __restvmx_* so prologues/epilogues preserve r3 `this`/return values
//      and never truncate callers.
//@category ShiftParity

import java.util.Locale;
import java.util.regex.Pattern;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.FlowOverride;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;

public class FixXenonProgram extends GhidraScript {

  private static final Pattern SAVE_MILLICODE =
      Pattern.compile("^__save(gprlr|fpr|vmx)_\\d+$");
  private static final Pattern REST_CALL_MILLICODE =
      Pattern.compile("^__rest(fpr|vmx)_\\d+$");
  private static final Pattern REST_TAIL_MILLICODE =
      Pattern.compile("^__restgprlr_\\d+$");

  private static boolean isReadOnlySection(String name) {
    if (name == null) return false;
    String n = name.toLowerCase(Locale.ROOT);
    return n.equals(".rdata") || n.equals("rdata")
        || n.equals(".pdata") || n.equals("pdata")
        || n.equals(".rodata") || n.equals("rodata")
        || n.equals(".xexid") || n.equals("xexid");
  }

  private static boolean isXenonVmx128Language(String langId) {
    if (langId == null) return false;
    String low = langId.toLowerCase(Locale.ROOT);
    return low.contains("xenon") || low.contains("vmx128");
  }

  @Override
  public void run() throws Exception {
    if (currentProgram == null) {
      printerr("[FixXenonProgram] no active program");
      return;
    }

    String langId = currentProgram.getLanguageID().getIdAsString();
    String cspecId = currentProgram.getCompilerSpec().getCompilerSpecID().getIdAsString();
    boolean hasVmx128 = isXenonVmx128Language(langId);
    println("[FixXenonProgram] program=" + currentProgram.getName()
        + " language=" + langId + " cspec=" + cspecId
        + " vmx128=" + hasVmx128);
    if (!hasVmx128) {
      println("[FixXenonProgram] WARNING: Language '" + langId
          + "' does not declare Xenon VMX128 SLEIGH support; "
          + "VMX128 vector instructions (vmulfp128/vmsum4fp128/lvx128) will emit halt_baddata().");
    }

    // 1. Mark read-only data sections non-writable so Ghidra inlines IEEE-754 constants.
    int roFixed = 0;
    int roAlready = 0;
    for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
      if (!isReadOnlySection(block.getName())) continue;
      boolean changed = false;
      if (block.isWrite()) {
        block.setWrite(false);
        changed = true;
      }
      if (block.isVolatile()) {
        block.setVolatile(false);
        changed = true;
      }
      if (changed) {
        roFixed++;
        println("[FixXenonProgram] marked read-only: " + block.getName()
            + " (" + block.getStart() + ".." + block.getEnd() + ")");
      } else {
        roAlready++;
      }
    }

    // 2. Apply Xenon MSVC millicode fixups (__save* / __rest*).
    // Note: ShiftGlue splits __savegprlr_15..31 etc. into chained 4-byte
    // fall-through functions. All __save* and __restfpr/__restvmx helpers are
    // called via `bl` and return to their caller; __restgprlr_* helpers are
    // tail-branched via `b` to restore callee-saved GPRs + LR and execute `blr`.
    Listing listing = currentProgram.getListing();
    int saveCount = 0;
    int restCallCount = 0;
    int restTailCount = 0;
    int inlineSet = 0;
    int noReturnCleared = 0;
    int flowOverridesCleared = 0;

    FunctionIterator fit = currentProgram.getFunctionManager().getFunctions(true);
    while (fit.hasNext()) {
      if (monitor.isCancelled()) break;
      Function fn = fit.next();
      String name = fn.getName();
      if (!name.startsWith("__save") && !name.startsWith("__rest")) continue;

      boolean isSave = SAVE_MILLICODE.matcher(name).matches();
      boolean isRestCall = REST_CALL_MILLICODE.matcher(name).matches();
      boolean isRestTail = REST_TAIL_MILLICODE.matcher(name).matches();
      if (!isSave && !isRestCall && !isRestTail) continue;

      if (isSave || isRestCall) {
        if (isSave) saveCount++;
        else restCallCount++;

        // Prologue / mid-epilogue bl-called helpers always return to the caller.
        if (fn.hasNoReturn()) {
          fn.setNoReturn(false);
          noReturnCleared++;
        }
        // Clear any bogus CALL_RETURN override at bl call sites to save/rest helpers.
        for (Reference ref : getReferencesTo(fn.getEntryPoint())) {
          if (!ref.getReferenceType().isCall()) continue;
          Instruction call = listing.getInstructionAt(ref.getFromAddress());
          if (call != null && call.getFlowOverride() == FlowOverride.CALL_RETURN) {
            call.setFlowOverride(FlowOverride.NONE);
            flowOverridesCleared++;
          }
        }
        // Inline register-save/restore helpers so Ghidra eliminates bogus
        // extra parameters / clobbered r3 `this` pointers in callers.
        if (!fn.isInline()) {
          fn.setInline(true);
          inlineSet++;
        }
      } else if (isRestTail) {
        restTailCount++;
        // __restgprlr_N restores callee-saved GPRs + LR and executes blr.
        // Inlining it lets the decompiler see the clean return and preserve r3.
        if (fn.hasNoReturn()) {
          fn.setNoReturn(false);
          noReturnCleared++;
        }
        if (!fn.isInline()) {
          fn.setInline(true);
          inlineSet++;
        }
      }
    }

    println(String.format(
        "[FixXenonProgram] DONE: ro_fixed=%d (already_ro=%d), millicode=(save=%d, rest_call=%d, rest_tail=%d), "
            + "inline_set=%d, noreturn_cleared=%d, flow_overrides_cleared=%d",
        roFixed, roAlready, saveCount, restCallCount, restTailCount,
        inlineSet, noReturnCleared, flowOverridesCleared));
  }
}
