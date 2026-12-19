// 解释器 handler 主体。**被两个宿主各包含一次**：
//   vm_switch.cc   → NEXT() 经 switch 分派
//   vm_threaded.cc → NEXT() 经 `goto *lbls[op]` 直接线索化
// 两种分派只差取指那一步，所以它们之间的比值是干净的单变量实验。
//
// 宿主必须先提供：
//   L(name)        → 标号
//   NEXT()         → 推进 pc 并分派
//   PUSH(v) POP() TOP()
//   FAIL_AT(line, msg)  设置错误并 goto finished
//   作用域变量：vm, p, code, ip, base, r, nfixed

L(NIL) {
  PUSH(kNil);
  NEXT();
}
L(FALSE) {
  PUSH(kFalse);
  NEXT();
}
L(TRUE) {
  PUSH(kTrue);
  NEXT();
}
L(KINT) {
  PUSH(p->k[ip->bx]);
  NEXT();
}
L(KNUM) {
  PUSH(p->k[ip->bx]);
  NEXT();
}
L(KSTR) {
  PUSH(p->k[ip->bx]);
  NEXT();
}

L(GETLOCAL) {
  const uint32_t slot = ip->a;
  const uint32_t here = static_cast<uint32_t>(ip - code);
  Value v = base[slot];
  const bool cell = slot < p->cell_slot.size() && p->cell_slot[slot] != 0u;
  if (cell) {
    if (!IsUpv(v)) FAIL_AT(p->line[here], "内部错误：单元槽里不是 upvalue");
    v = vm->arena.As<UpvObj>(AsHandle(v))->v;
  }
  if (v == kBad) FAIL_AT(p->line[here], "读取未赋值的局部变量");
  PUSH(v);
  NEXT();
}

L(GETSLOT) {
  PUSH(base[ip->a]);
  NEXT();
}

L(SETLOCAL) {
  const uint32_t slot = ip->a;
  const Value v = POP();
  if (slot < p->cell_slot.size() && p->cell_slot[slot] != 0u) {
    Value cell = base[slot];
    if (!IsUpv(cell)) {
      cell = HMkCell(kBad, 0, 0, vm, 0);
      if (cell == kBad) goto finished;
      base[slot] = cell;
    }
    vm->arena.As<UpvObj>(AsHandle(cell))->v = v;
  } else {
    base[slot] = v;
  }
  NEXT();
}

L(GETUPVAL) {
  v_scratch = HGetUpval(base[0], 0, 0, vm, ip->a);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}

L(SETUPVAL) {
  const Value val = POP();
  v_scratch = HSetUpval(base[0], val, 0, vm, ip->a);
  if (v_scratch == kBad) goto finished;
  NEXT();
}

L(GETGLOBAL) {
  PUSH(vm->jv.globals[ip->bx]);
  NEXT();
}
L(SETGLOBAL) {
  vm->jv.globals[ip->bx] = POP();
  NEXT();
}

// 算术：整数快路径内联，溢出/浮点/异型一律甩给 helper。
// helper 是唯一语义定义点，tier1/tier2 也调它，所以三档不可能算出不同结果。
L(ADD) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  if (LUM_LIKELY(IsInt(a) && IsInt(b))) {
    int32_t r32;
    if (IntAdd(AsInt(a), AsInt(b), &r32)) {
      PUSH(MkInt(r32));
      NEXT();
    }
    PUSH(MkNum(static_cast<double>(AsInt(a)) + static_cast<double>(AsInt(b))));
    NEXT();
  }
  v_scratch = HAdd(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(SUB) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  if (LUM_LIKELY(IsInt(a) && IsInt(b))) {
    int32_t r32;
    if (IntSub(AsInt(a), AsInt(b), &r32)) {
      PUSH(MkInt(r32));
      NEXT();
    }
    PUSH(MkNum(static_cast<double>(AsInt(a)) - static_cast<double>(AsInt(b))));
    NEXT();
  }
  v_scratch = HSub(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(MUL) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  if (LUM_LIKELY(IsInt(a) && IsInt(b))) {
    int32_t r32;
    if (IntMul(AsInt(a), AsInt(b), &r32)) {
      PUSH(MkInt(r32));
      NEXT();
    }
    PUSH(MkNum(static_cast<double>(AsInt(a)) * static_cast<double>(AsInt(b))));
    NEXT();
  }
  v_scratch = HMul(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(DIV) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  v_scratch = HDiv(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(IDIV) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  v_scratch = HIDiv(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(MOD) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  v_scratch = HMod(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(POW) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  v_scratch = HPow(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(NEG) {
  Value a = POP();
  v_scratch = HNeg(a, 0, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(NOT) {
  Value a = POP();
  PUSH(Truthy(a) ? kFalse : kTrue);
  NEXT();
}

L(EQ) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  if (LUM_LIKELY(IsInt(a) && IsInt(b))) {
    PUSH(AsInt(a) == AsInt(b) ? kTrue : kFalse);
    NEXT();
  }
  v_scratch = HEq(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(LT) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  if (LUM_LIKELY(IsInt(a) && IsInt(b))) {
    PUSH(AsInt(a) < AsInt(b) ? kTrue : kFalse);
    NEXT();
  }
  v_scratch = HLt(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}
L(LE) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  if (LUM_LIKELY(IsInt(a) && IsInt(b))) {
    PUSH(AsInt(a) <= AsInt(b) ? kTrue : kFalse);
    NEXT();
  }
  v_scratch = HLe(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}

L(STRCAT) {
  Value b = POP();
  Value a = POP();
  ProfileBinOps(p, static_cast<uint32_t>(ip - code), a, b);
  v_scratch = HStrCat(a, b, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}

L(JMP) {
  ip = code + ip->bx;
  r = base + nfixed + p->rdelta[ip - code];
  NEXT_AT();
}
// JZ/JNZ 窥视不弹（短路求值需要保留操作数当结果），JZP/JNZP 弹（if/while 条件）。
// 两类跳区分开，发射器跟踪的栈深度才和落点真实深度一致。
L(JZ) {
  if (!Truthy(TOP())) {
    ip = code + ip->bx;
    r = base + nfixed + p->rdelta[ip - code];
    NEXT_AT();
  }
  NEXT();
}
L(JNZ) {
  if (Truthy(TOP())) {
    ip = code + ip->bx;
    r = base + nfixed + p->rdelta[ip - code];
    NEXT_AT();
  }
  NEXT();
}
L(JZP) {
  const Value t = POP();
  if (!Truthy(t)) {
    ip = code + ip->bx;
    r = base + nfixed + p->rdelta[ip - code];
    NEXT_AT();
  }
  NEXT();
}
L(JNZP) {
  const Value t = POP();
  if (Truthy(t)) {
    ip = code + ip->bx;
    r = base + nfixed + p->rdelta[ip - code];
    NEXT_AT();
  }
  NEXT();
}

L(FPREP) {
  v_scratch = LumFprep(vm, base, ip->a, 0);
  if (v_scratch == kBad) goto finished;
  if (v_scratch != 0) {
    ip = code + ip->bx;
    r = base + nfixed + p->rdelta[ip - code];
    NEXT_AT();
  }
  NEXT();
}

L(FLOOP) {
  const uint32_t fl = static_cast<uint32_t>(ip - code);
  v_scratch = LumFloop(vm, base, ip->a, fl);
  if (v_scratch == kBad) goto finished;
  if (v_scratch == 0) {
    NEXT();
  }
  TrySpecialize(vm, p, fl, base, &v_scratch, &specialized);
  if (specialized) goto finished_osr;
  ip = code + ip->bx;
  r = base + nfixed + p->rdelta[ip - code];
  NEXT_AT();
}

L(NEWARR) {
  v_scratch = HNewArr(MkInt(static_cast<int32_t>(ip->a)), 0, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}

L(AREAD) {
  Value idx = POP();
  Value arr = POP();
  v_scratch = ArrayRead(vm, arr, idx, p->line[ip - code]);
  if (v_scratch == kBad) goto finished;
  ProfileArr(vm, p, static_cast<uint32_t>(ip - code), arr);
  PUSH(v_scratch);
  NEXT();
}

L(AWRITE) {
  Value val = POP();
  Value idx = POP();
  Value arr = POP();
  Handle nh = 0;
  v_scratch = ArrayWriteSlow(vm, arr, idx, val, p->line[ip - code], &nh);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}

L(ASIZE) {
  Value arr = POP();
  v_scratch = HAsize(arr, 0, 0, vm, 0);
  if (v_scratch == kBad) goto finished;
  PUSH(v_scratch);
  NEXT();
}

L(MKCLOSURE) {
  const uint32_t nup = p->protos[ip->bx]->ups.size();
  const uint32_t first = static_cast<uint32_t>(r - nup - base);
  v_scratch = LumClosure(vm, base, (ip->bx & 0xffffu) | (nup << 16), first);
  if (v_scratch == kBad) goto finished;
  r -= nup;
  PUSH(v_scratch);
  NEXT();
}

L(CALL) {
  const uint32_t nargs = ip->a;
  Value* cframe = r - nargs - 1;
  vm->jv.stats[kStatCalls]++;
  // 被调方的 arity 规整、tier 分派与升 tier 触发都在 VmCallFrame 里（唯一实现点）
  v_scratch = VmCallFrame(vm, cframe, nargs, p->line[ip - code]);
  if (v_scratch == kBad) goto finished;
  r = cframe + 1;
  *cframe = v_scratch;
  NEXT();
}

L(RET) {
  result = POP();
  goto finished;
}

L(POP) {
  --r;
  NEXT();
}

L(MKCELL) {
  const uint32_t slot = ip->a;
  Value cell = HMkCell(base[slot], 0, 0, vm, 0);
  if (cell == kBad) goto finished;
  base[slot] = cell;
  NEXT();
}
