import type { Game } from '@ootmm/data';
import type { Settings } from '@ootmm/core';
import type { Expr } from './types';
import type { ResolvedWorldFlags } from '../world';

import { gameId } from '@ootmm/data';
import { canonicalExpr } from './compile';
import { blockedMacros } from '../data/transport';
import { itemByID } from '../items';

import {
  annotate,
  exprTrue,
  exprEnemy,
  exprFalse,
  exprAnd,
  exprOr,
  exprHas,
  exprRenewable,
  exprEvent,
  exprMasks,
  exprSetting,
  exprNot,
  exprCond,
  exprTrick,
  exprSpecial,
  exprOotTime,
  exprMmTime,
  exprLicense,
  exprPrice,
  exprFish,
  exprFlagOn,
  exprFlagOff,
  exprAgeString,
  exprSongEventOot,
  exprSongEventMm
} from './builder';

const SIMPLE_TOKENS = ['||', '&&', '(', ')', ',', 'true', 'false', '!', '+', '-'] as const;

type TokenSimple = { type: typeof SIMPLE_TOKENS[number] };
type TokenEOF = { type: 'EOF' };
type TokenIdentifier = { type: 'identifier', value: string };
type TokenNumber = { type: 'number', value: number };
type Token = TokenSimple | TokenEOF | TokenIdentifier | TokenNumber;
type TokenType = Token['type'];
type TokenOfType<T> = Extract<Token, { type: T }>;
type TokenValue<T> = TokenOfType<T> extends { value: infer TT; } ? TT : true;

type ParseContext = {
  buffer: string;
  cursor: number;
  next?: Token;
  macroValues: {[k: string]: Token};
};

type Macro = {
  args: string[];
  buffer: string;
};

export class ExprParser {
  private ctx: ParseContext[] = [];
  private macros: {[k: string]: Macro} = {};
  private vars: Map<string, number> = new Map;
  private macroSpecializations = new Map<string, string>();
  private parsedMacros = new Map<string, Expr>();
  private macroCacheDepth = 0;
  private enemyMacros = new Map<string, string>();

  addEnemyMacro(name: string, target: string) {
    this.parsedMacros.clear();
    this.enemyMacros.set(name, target);
  }

  withMacroCache<T>(parse: () => T): T {
    if (!this.macroCacheDepth)
      this.parsedMacros.clear();
    ++this.macroCacheDepth;
    try {
      return parse();
    }
    finally {
      if (!--this.macroCacheDepth)
        this.parsedMacros.clear();
    }
  }

  constructor(private settings: Settings, private resolvedFlags: ResolvedWorldFlags, private game: Game, readonly traceRules = false) {}

  addMacro(name: string, args: string[], buffer: string) {
    this.parsedMacros.clear();
    this.macros[name] = { args, buffer };
  }

  addMacroSpecialization(name: string, args: readonly (string | number)[], buffer: string) {
    const macro = this.macros[name];
    if (!macro || macro.args.length !== args.length)
      throw new Error(`Invalid macro specialization: ${name}`);
    const key = name + JSON.stringify(args);
    if (this.macroSpecializations.has(key))
      throw new Error(`Duplicate macro specialization: ${name}`);
    this.parsedMacros.clear();
    this.macroSpecializations.set(key, buffer);
  }

  addVar(name: string, value: number) {
    this.parsedMacros.clear();
    this.vars.set(name, value);
  }

  private traversal?: keyof typeof blockedMacros;
  readonly carryUses = new Set<string>();

  parse(input: string, traversal?: keyof typeof blockedMacros) {
    return canonicalExpr(this.parseRule(input, traversal));
  }
  parseRule(input: string, traversal?: keyof typeof blockedMacros) {
    this.traversal = traversal;
    if (!this.macroCacheDepth)
      this.parsedMacros.clear();
    this.ctx.push({ buffer: input, cursor: 0, macroValues: {} });

    const expr = this.parseExpr();
    if (expr === undefined) {
      throw this.error("Expected expression");
    }
    this.expect('EOF');
    this.ctx = [];
    return expr;
  }

  private parseVar(): number | undefined {
    const kw = this.accept('identifier');
    if (kw !== 'var') {
      return undefined;
    }
    this.expect('(');
    const name = this.expect('identifier');
    this.expect(')');
    if (this.vars.has(name)) {
      return this.vars.get(name)!;
    } else {
      throw this.error(`Unknown var ${name}`);
    }
  }

  private parseNumericSingle(): number | undefined {
    let v;
    v = this.accept('number');
    if (v !== undefined) {
      return v;
    }
    v = this.parseVar();
    if (v !== undefined) {
      return v;
    }

    if (this.accept('(')) {
      const nexpr = this.parseNumeric();
      if (nexpr === undefined) {
        throw this.error("Expected math expression");
      }
      this.expect(')');
      return nexpr;
    }
  }

  private parseNumeric(): number | undefined {
    return this.parseNumericAdd();
  }

  private parseNumericAdd(): number | undefined {
    let value = 0;
    const first = this.parseNumericSingle();
    if (first === undefined) {
      return undefined;
    }
    value = first;
    for (;;) {
      let substract = false;
      if (this.accept('-')) {
        substract = true;
      } else if (!this.accept('+')) {
        break;
      }
      const next = this.parseNumericSingle();
      if (next === undefined) {
        throw this.error("Expected number");
      }
      if (substract) {
        value -= next;
      } else {
        value += next;
      }
    }
    return value;
  }

  private parseExprTrue(): Expr | undefined {
    if (this.accept('true')) {
      return exprTrue();
    }
  }

  private parseExprFalse(): Expr | undefined {
    if (this.accept('false')) {
      return exprFalse();
    }
  }

  private parseExprNot(): Expr | undefined {
    if (this.accept('!')) {
      const expr = this.parseExprSingle();
      if (expr === undefined) {
        throw this.error("Expected expression");
      }
      return exprNot(expr);
    }
  }

  /* This could be a macro once macros properly handle parens */
  private parseExprCond(): Expr | undefined {
    if (this.peek('identifier') !== 'cond') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const cond = this.parseExpr();
    if (cond === undefined) {
      throw this.error("Expected expression");
    }
    this.expect(',');
    const then = this.parseExpr();
    if (then === undefined) {
      throw this.error("Expected expression");
    }
    this.expect(',');
    const otherwise = this.parseExpr();
    if (otherwise === undefined) {
      throw this.error("Expected expression");
    }
    this.expect(')');
    return exprCond(cond, then, otherwise);
  }

  private parseExprAge(): Expr | undefined {
    if (this.peek('identifier') !== 'age') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const age = this.expect('identifier');
    if (age !== 'child' && age !== 'adult') {
      throw this.error(`Expected child or adult at ${this.ctx[0].cursor}`);
    }
    this.expect(')');
    return exprAgeString(age);
  }

  private parseExprHas(): Expr | undefined {
    if (this.peek('identifier') !== 'has') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const itemName = this.expect('identifier');
    const item = itemByID(gameId(this.game, itemName, '_'));
    let count = 1;
    if (this.accept(',')) {
      const n = this.parseNumeric();
      if (n === undefined) {
        throw this.error("Expected number");
      }
      count = n;
    }
    this.expect(')');
    return exprHas(item, count);
  }

  private parseExprRenewable(): Expr | undefined {
    if (this.peek('identifier') !== 'renewable') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const itemName = this.expect('identifier');
    const item = itemByID(gameId(this.game, itemName, '_'));
    this.expect(')');
    return exprRenewable(item);
  }

  private parseExprLicense(): Expr | undefined {
    if (this.peek('identifier') !== 'license') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const itemName = this.expect('identifier');
    const item = itemByID(gameId(this.game, itemName, '_'));
    this.expect(')');
    return exprLicense(item);
  }

  private parseExprEvent(): Expr | undefined {
    if (this.peek('identifier') !== 'event') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const event = gameId(this.game, this.expect('identifier'), '_');
    this.expect(')');
    if (event.startsWith(this.game.toUpperCase() + '_CARRY_'))
      this.carryUses.add(event.slice(this.game.length + 7).toLowerCase());
    return exprEvent(event);
  }

  private parseExprMasks(): Expr | undefined {
    if (this.peek('identifier') !== 'masks') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const count = this.parseNumeric();
    if (count === undefined) {
      throw this.error("Expected number");
    }
    this.expect(')');
    return exprMasks(count);
  }

  private parseExprSetting(): Expr | undefined {
    let value: string | undefined;
    if (this.peek('identifier') !== 'setting') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const key = this.expect('identifier');
    if (this.accept(',')) {
      value = this.expect('identifier');
    }
    this.expect(')');
    return exprSetting(this.settings, this.resolvedFlags, key, value);
  }

  private parseExprTrick(): Expr | undefined {
    if (this.peek('identifier') !== 'trick') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const trick = this.expect('identifier');
    this.expect(')');
    const enabled = exprTrick(this.settings, trick);
    return this.traceRules ? annotate(enabled, ['Trick · ' + trick]) : enabled;
  }

  private parseExprSpecial(): Expr | undefined {
    if (this.peek('identifier') !== 'special') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const special = this.expect('identifier');
    this.expect(')');
    return exprSpecial(this.settings, special);
  }

  private parseExprOotTime(): Expr | undefined {
    if (this.peek('identifier') !== 'oot_time') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const time = this.expect('identifier');
    this.expect(')');
    return exprOotTime(time);
  }

  private parseExprMmTime(): Expr | undefined {
    if (this.peek('identifier') !== 'mm_time') {
      return undefined;
    }
    const slices: string[] = [];
    this.accept('identifier');
    this.expect('(');
    const operator = this.expect('identifier');
    this.expect(',');
    slices.push(this.expect('identifier'));
    while (this.accept(',')) {
      slices.push(this.expect('identifier'));
    }
    this.expect(')');
    return exprMmTime(operator, slices);
  }

  private parseExprPrice(): Expr | undefined {
    if (this.peek('identifier') !== 'price') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const range = this.expect('identifier');
    this.expect(',');
    const id = this.expect('number');
    this.expect(',');
    const max = this.expect('number');
    this.expect(')');
    return exprPrice(range, id, max);
  }

  private parseExprSongEventOot(): Expr | undefined {
    if (this.peek('identifier') !== '_song_event_oot') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const id = this.expect('number');
    this.expect(',');
    const cmp = this.expect('number');
    this.expect(')');
    return exprSongEventOot(id, cmp);
  }

  private parseExprSongEventMm(): Expr | undefined {
    if (this.peek('identifier') !== '_song_event_mm') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const id = this.expect('number');
    this.expect(',');
    const cmp = this.expect('number');
    this.expect(')');
    return exprSongEventMm(id, cmp);
  }

  private parseExprFish(): Expr | undefined {
    if (this.peek('identifier') !== 'has_pond_fish') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const ageAndType = this.expect('identifier');
    this.expect(',');
    const minPounds = this.expect('number');
    this.expect(',');
    const maxPounds = this.expect('number');
    this.expect(')');
    return exprFish(ageAndType, minPounds, maxPounds);
  }

  private parseExprFlagOn(): Expr | undefined {
    if (this.peek('identifier') !== 'flag_on') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const flag = this.expect('identifier');
    this.expect(')');
    return exprFlagOn(flag);
  }

  private parseExprFlagOff(): Expr | undefined {
    if (this.peek('identifier') !== 'flag_off') {
      return undefined;
    }
    this.accept('identifier');
    this.expect('(');
    const flag = this.expect('identifier');
    this.expect(')');
    return exprFlagOff(flag);
  }

  private parseMacro(): Expr | undefined {
    /* Check for a macro with the given name */
    const name = this.peek('identifier');
    if (name === undefined) {
      return undefined;
    }
    const macro = this.macros[name];
    if (macro === undefined) {
      return undefined;
    }
    this.accept('identifier');

    /* We found a match - parse the macro arguments */
    const args: Token[] = [];
    if (this.accept('(')) {
      if (!this.accept(')')) {
        for (;;) {
          const arg = this.popNextToken();
          if (arg.type !== 'number' && arg.type !== 'identifier') {
            throw this.error(`Expected number or identifier at ${this.ctx[0].cursor}`);
          }
          args.push(arg);
          if (this.accept(')')) {
            break;
          }
          this.expect(',');
        }
      }
    }

    /* Check that the number of arguments matches */
    if (args.length !== macro.args.length) {
      throw this.error(`Expected ${macro.args.length} arguments at ${this.ctx[0].cursor}`);
    }

    if (this.traversal && blockedMacros[this.traversal].has(name))
      return exprFalse();
    const cacheKey = (this.traversal ?? '') + ':' + name + JSON.stringify(args);
    const cached = this.parsedMacros.get(cacheKey);
    if (cached)
      return cached;

    /* Zip the arguments */
    const macroValues: {[k: string]: Token} = {};
    for (let i = 0; i < macro.args.length; i++) {
      macroValues[macro.args[i]] = args[i];
    }

    /* Setup the context */
    const specialization = this.macroSpecializations.get(name + JSON.stringify(args.map(arg => 'value' in arg ? arg.value : undefined)));
    this.ctx.push({ buffer: specialization ?? macro.buffer, cursor: 0, macroValues });

    /* Parse */
    const expr = this.parseExpr();
    if (expr === undefined) {
      throw this.error("Expected expression");
    }
    this.expect('EOF');
    this.ctx.pop();
    const target = this.enemyMacros.get(name);
    let result = target === undefined ? expr : exprEnemy(name, target, expr);
    if (this.traceRules) {
      const params = args.map(arg => 'value' in arg ? arg.value : '').join(', ');
      result = annotate(result, [args.length ? name + '(' + params + ')' : name]);
    }
    this.parsedMacros.set(cacheKey, result);
    return result;
  }

  private parseExprSingle(): Expr | undefined {
    if (this.accept('(')) {
      const expr = this.parseExpr();
      this.expect(')');
      return expr;
    }
    return this.parseExprTrue()
      || this.parseExprFalse()
      || this.parseExprNot()
      || this.parseExprCond()
      || this.parseExprAge()
      || this.parseExprHas()
      || this.parseExprRenewable()
      || this.parseExprLicense()
      || this.parseExprEvent()
      || this.parseExprMasks()
      || this.parseExprSetting()
      || this.parseExprTrick()
      || this.parseExprSpecial()
      || this.parseExprOotTime()
      || this.parseExprMmTime()
      || this.parseExprPrice()
      || this.parseExprSongEventOot()
      || this.parseExprSongEventMm()
      || this.parseExprFish()
      || this.parseExprFlagOn()
      || this.parseExprFlagOff()
      || this.parseMacro();
  }

  private parseExpr(): Expr | undefined {
    const first = this.parseExprSingle();
    if (first === undefined) {
      return undefined;
    }

    if (this.accept('&&')) {
      const exprs = [first];
      do {
        const next = this.parseExprSingle();
        if (next === undefined) {
          throw this.error(`Expected expression after &&`);
        }
        exprs.push(next);
      } while (this.accept('&&'));
      if (this.peek('||')) {
        throw this.error(`Ambiguous OR after AND`);
      }
      return exprAnd(exprs);
    }

    if (this.accept('||')) {
      const exprs = [first];
      do {
        const next = this.parseExprSingle();
        if (next === undefined) {
          throw this.error(`Expected expression after ||`);
        }
        exprs.push(next);
      } while (this.accept('||'));
      if (this.peek('&&')) {
        throw this.error(`Ambiguous AND after OR`);
      }
      return exprOr(exprs);
    }

    return first;
  }

  private skipWhitespace() {
    const ctx = this.ctx[this.ctx.length - 1];
    for (;;) {
      const c = ctx.buffer[ctx.cursor];
      if (c !== ' ' && c !== '\t' && c !== '\n') {
        break;
      }
      ctx.cursor++;
    }
  }

  private expect<T extends TokenType>(t: T): TokenValue<T> {
    const token = this.accept(t);
    if (token === undefined) {
      throw this.error(`Expected token ${t} at ${this.ctx[0].cursor}`);
    }
    return token;
  }

  private accept<T extends TokenType>(t: T): TokenValue<T> | undefined {
    const p = this.peek(t);
    if (p !== undefined) {
      this.ctx[this.ctx.length - 1].next = undefined;
      return p;
    }
    return undefined;
  }

  private peek<T extends TokenType>(t: T): TokenValue<T> | undefined {
    const next = this.nextToken();
    if (next.type === t) {
      return (next as any).value === undefined ? true as TokenValue<T> : (next as any).value;
    }
    return undefined;
  }

  private popNextToken(): Token {
    const t = this.nextToken();
    this.ctx[this.ctx.length - 1].next = undefined;
    return t;
  }

  private nextToken(): Token {
    const ctx = this.ctx[this.ctx.length - 1];
    if (!ctx.next) {
      ctx.next = this.parseNextToken();
    }
    return ctx.next;
  }

  private parseNextToken(): Token {
    const ctx = this.ctx[this.ctx.length - 1];

    /* Skip whitespace */
    this.skipWhitespace();

    /* Check for EOF */
    if (ctx.cursor >= ctx.buffer.length) {
      return { type: 'EOF' };
    }

    /* Check for a simple token */
    for (const t of SIMPLE_TOKENS) {
      const str = ctx.buffer.substring(ctx.cursor, ctx.cursor + t.length);
      if (str === t) {
        ctx.cursor += t.length;
        return { type: t };
      }
    }

    /* Check for an identifier */
    if (/[a-zA-Z_]/.test(ctx.buffer[ctx.cursor] || '')) {
      const start = ctx.cursor;
      while (/[a-zA-Z0-9_]/.test(ctx.buffer[ctx.cursor] || '')) {
        ctx.cursor++;
      }
      const str = ctx.buffer.substring(start, ctx.cursor);

      /* Might be a macro argument */
      if (str in ctx.macroValues) {
        return ctx.macroValues[str];
      }

      return { type: 'identifier', value: str };
    }

    /* Check for an hex number */
    if (ctx.buffer[ctx.cursor] === '0' && ctx.buffer[ctx.cursor + 1] === 'x') {
      if (!/[0-9a-fA-F]/.test(ctx.buffer[ctx.cursor] || '')) {
        throw this.error(`Expected hex number at ${ctx.cursor}`);
      }
      ctx.cursor += 2;
      const start = ctx.cursor;
      while (/[0-9a-fA-F]/.test(ctx.buffer[ctx.cursor] || '')) {
        ctx.cursor++;
      }
      const str = ctx.buffer.substring(start, ctx.cursor);
      return { type: 'number', value: parseInt(str, 16) };
    }

    /* Check for a decimal number */
    if (/[0-9]/.test(ctx.buffer[ctx.cursor] || '')) {
      const start = ctx.cursor;
      while (/[0-9]/.test(ctx.buffer[ctx.cursor] || '')) {
        ctx.cursor++;
      }
      const str = ctx.buffer.substring(start, ctx.cursor);
      return { type: 'number', value: parseInt(str) };
    }

    /* Unknown token */
    throw this.error(`Unknown token at ${ctx.cursor}`);
  }

  private error(msg: string) {
    return new Error(msg + "\nwhen parsing `" + this.ctx[0].buffer + "`\nTrace:\n" + this.ctx.map(x => '    ' + x.buffer).join('\n'));
  }
};
