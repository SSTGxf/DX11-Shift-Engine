// Applies a tab-separated knowledge table (function starts, recorded names,
// vtable labels, and plate notes) to a Ghidra program during headless import
// or re-application (SPVA-07 / SPVA-12).
//
// Row formats (hex address without 0x):
//   function <addr> <sub_name>
//   name     <addr> <name> <confidence>
//   vtable   <addr> <class>
//   note     <addr> <text> <confidence>
//@category ShiftParity

import java.io.BufferedReader;
import java.io.FileReader;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import ghidra.util.exception.DuplicateNameException;

public class ApplyKnowledgeTable extends GhidraScript {

  private static String sanitizeSymbol(String text) {
    String s = text.replaceAll("[^A-Za-z0-9_]+", "_").replaceAll("_+", "_");
    s = s.replaceAll("^_|_$", "");
    if (s.isEmpty()) return "unnamed";
    if (Character.isDigit(s.charAt(0))) s = "_" + s;
    return s.length() > 120 ? s.substring(0, 120) : s;
  }

  private void appendPlate(Address at, String text) {
    String old = getPlateComment(at);
    if (old != null && old.contains(text)) return;
    setPlateComment(at, (old == null || old.isEmpty()) ? text : old + "\n" + text);
  }

  private void renameFunction(Function fn, String name) throws Exception {
    if (fn.getName().equals(name) || fn.getName().startsWith(name + "_")) return;
    try {
      fn.setName(name, SourceType.IMPORTED);
    } catch (DuplicateNameException ex) {
      fn.setName(name + "_" + fn.getEntryPoint(), SourceType.IMPORTED);
    }
  }

  @Override
  public void run() throws Exception {
    String[] args = getScriptArgs();
    if (args.length < 1) {
      printerr("[ApplyKnowledgeTable] usage: ApplyKnowledgeTable <rows.tsv>");
      return;
    }

    int functions = 0, cleared = 0, names = 0, vtables = 0, notes = 0, skipped = 0;
    try (BufferedReader in = new BufferedReader(new FileReader(args[0]))) {
      String line;
      while ((line = in.readLine()) != null) {
        if (monitor.isCancelled()) break;
        String[] f = line.split("\t");
        if (f.length < 3) continue;
        Address at = toAddr(Long.parseLong(f[1], 16));
        if (currentProgram.getMemory().getBlock(at) == null) {
          skipped++;
          continue;
        }
        switch (f[0]) {
          case "function": {
            if (getFunctionAt(at) == null) {
              Data data = currentProgram.getListing().getDefinedDataContaining(at);
              if (data != null) {
                clearListing(data.getMinAddress(), data.getMaxAddress());
                cleared++;
              }
              disassemble(at);
              Function fn = createFunction(at, f[2]);
              if (fn != null) functions++;
            }
            break;
          }
          case "name": {
            String conf = f.length > 3 ? f[3] : "guess";
            Function fn = getFunctionAt(at);
            if (fn != null && !"guess".equals(conf)) {
              renameFunction(fn, sanitizeSymbol(f[2]));
            }
            appendPlate(at, f[2] + " (" + conf + ", ShiftParity)");
            names++;
            break;
          }
          case "vtable": {
            String label = "vtable_" + sanitizeSymbol(f[2]);
            if (getSymbolAt(at) == null || !getSymbolAt(at).getName().startsWith("vtable_")) {
              try {
                createLabel(at, label, true, SourceType.IMPORTED);
              } catch (DuplicateNameException ex) {
                createLabel(at, label + "_" + at, true, SourceType.IMPORTED);
              }
            }
            setEOLComment(at, "vtable of " + f[2]);
            vtables++;
            break;
          }
          case "note": {
            String conf = f.length > 3 ? f[3] : "guess";
            appendPlate(at, f[2] + " (" + conf + ", ShiftParity)");
            notes++;
            break;
          }
          default:
            break;
        }
      }
    }

    println(String.format(
        "[ApplyKnowledgeTable] DONE: functions=%d (cleared_data=%d), names=%d, vtables=%d, notes=%d, skipped=%d",
        functions, cleared, names, vtables, notes, skipped));
  }
}
