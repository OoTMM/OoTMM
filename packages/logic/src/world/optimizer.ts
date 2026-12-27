import type { PlayerItems } from '../items';
import type { Expr } from '../expr';
import type { World } from './types';

import { makePlayerItem } from '../items';
import { annotate, exprEnemy, exprAnd, exprFalse, exprOr, exprTrue } from '../expr';

export function exprTransform(expr: Expr, cb: (x: Expr) => Expr | null): Expr {
  let rebuilt = expr;
  switch (expr.type) {
    case 'enemy': rebuilt = exprEnemy(expr.name, expr.target, exprTransform(expr.expr, cb)); break;
    case 'and': rebuilt = exprAnd(expr.exprs.map(e => exprTransform(e, cb))); break;
    case 'or': rebuilt = exprOr(expr.exprs.map(e => exprTransform(e, cb))); break;
  }
  const result = cb(rebuilt) ?? rebuilt;
  return result === expr ? result : annotate(result, expr.notes);
}

function transformEvalExprMap(exprMap: Record<string, Expr>, cb: (e: Expr) => Expr | null): Record<string, Expr> {
  const newExprMap: Record<string, Expr> = {};
  for (const k in exprMap) {
    const oldExpr = exprMap[k];
    const newExpr = exprTransform(oldExpr, cb);
    newExprMap[k] = newExpr;
  }
  return newExprMap;
}

function transformWorldExprs(world: World, cb: (e: Expr) => Expr | null): World {
  for (const name in world.areas) {
    const area = world.areas[name];
    area.exits = transformEvalExprMap(area.exits, cb);
    area.events = transformEvalExprMap(area.events, cb);
    area.gossip = transformEvalExprMap(area.gossip, cb);
    area.locations = transformEvalExprMap(area.locations, cb);

    if (area.stay) {
      area.stay = area.stay.map(x => exprTransform(x, cb));
    }
  }

  return world;
}

export function optimizeWorldStartingAndPool(world: World, worldId: number, startingItems: PlayerItems, allItems: PlayerItems): World {
  return transformWorldExprs(world, (e) => {
    if (e.type === 'item') {
      const pi = makePlayerItem(e.item, worldId);

      if ((startingItems.get(pi) || 0) >= e.count) {
        return world.exprParsers.oot.traceRules ? annotate(exprTrue(), ['Starting item · ' + e.item.id]) : exprTrue();
      }

      if ((allItems.get(pi) || 0) < e.count) {
        return exprFalse();
      }

      return null;
    }

    if (e.type === 'license') {
      const pi = makePlayerItem(e.item, worldId);

      if (startingItems.has(pi)) {
        return world.exprParsers.oot.traceRules ? annotate(exprTrue(), ['Starting item · ' + e.item.id]) : exprTrue();
      }

      if (!allItems.has(pi)) {
        return exprFalse();
      }

      return null;
    }

    if (e.type === 'renewable') {
      const pi = makePlayerItem(e.item, worldId);

      if (!allItems.has(pi)) {
        return exprFalse();
      }

      return null;
    }

    return null;
  });
}
